#pragma once
#include "SwitchbackLink.h"
#include "SwitchbackEndless.h"
#include "SwitchbackChallenges.h"

namespace SwitchbackApp {
constexpr char RecordKey[] = "railBest";
constexpr char DistanceKey[] = "railEndless2";
constexpr char CarKey[] = "sprintCar";
// Revised solo circuits have their own records. The earlier times remain in flash.
constexpr const char *CourseRecords[][Switchback::CourseCount] = {
  {RecordKey, "cliffBest2", "floodBest2"},
  {"railVector", "cliffVector2", "floodVector2"},
  {"railRocket", "cliffRocket2", "floodRocket2"},
  {"railRally", "cliffRally2", "floodRally2"},
};
constexpr const char *DistanceRecords[] = {DistanceKey, "endVector2", "endRocket2", "endRally2"};
static_assert(sizeof(CourseRecords) / sizeof(*CourseRecords) == Switchback::CarCount &&
              sizeof(DistanceRecords) / sizeof(*DistanceRecords) == Switchback::CarCount,
              "Each car has separate lap and distance records");
struct RaceAudio {
  uint32_t boostMs=0, bumpMs=0, skidAt=0;
  uint8_t laps=0, charges=1;
  bool finished=false, drifting=false;

  void update(const Switchback::Trial &car,uint32_t now) {
    if (car.finished && !finished) playSound(Sound::Win,now);
    else if (car.laps>laps) playSound(Sound::Target,now);
    else if (car.boostMs>boostMs) playSound(Sound::RaceBoost,now);
    else if (car.charges>charges) playSound(Sound::Pickup,now);
    else if (car.bumpMs && !bumpMs) playSound(Sound::RaceBump,now);
    else if (car.drifting && (!drifting || now-skidAt>=265)) {
      playSound(Sound::RaceSkid,now);
      skidAt=now;
    }
    boostMs=car.boostMs;bumpMs=car.bumpMs;laps=car.laps;
    charges=car.charges;finished=car.finished;drifting=car.drifting;
  }
};

enum Mode : uint8_t { Solo, Endless, Host, Join, Challenges, Garage, ModeCount };
enum Page : uint8_t { Choose, TimeTrial, Endurance, Wireless, GaragePage, ChallengeMenu, ChallengeCode, ChallengeRun };
Mode selected = Solo;
Switchback::CourseId selectedCourse = Switchback::CourseId::RailYard;
Switchback::CarId selectedCar = Switchback::CarId::Classic, pendingCar = Switchback::CarId::Classic;
bool garageError = false;
Page page = Choose;

Switchback::Trial trial;
Switchback::EndlessRun endless;
Switchback::RaceSession match;
RaceAudio audio;
uint32_t clockAt = 0, record = 0, distanceRecord = 0, checkpointAt = 0, sentAt = 0, leavingAt = 0;
bool paused = false, queuedBoost = false, newRecord = false, radioError = false;

uint8_t queuedDrive = 0;
bool newGhost = false;
Switchback::Ghost ghost, recording;
constexpr const char *GhostKeys[] = {"railGhost1", "cliffGhost1", "floodGhost1"};
static_assert(sizeof(GhostKeys) / sizeof(*GhostKeys) == Switchback::CourseCount, "Each course has a ghost");

Switchback::Challenge challenge{};
char code[Switchback::CodeLength + 1] = {};
uint8_t codeDigit = 0;
bool enterCode = false, invalidCode = false, challengeArmed = false;
uint32_t challengeBest = 0, challengeBestKey = 0;

inline uint32_t challengeKey() {
  return (challenge.seed << 2) | uint8_t(challenge.car);
}

inline void loadGhost() {
  ghost = {};
  if (!storageReady) return;
  const char *key = GhostKeys[uint8_t(selectedCourse)];
  const size_t bytes = prefs.getBytesLength(key);
  if (bytes <= sizeof(ghost) && bytes && prefs.getBytes(key, &ghost, bytes) == bytes && ghost.valid(bytes)) return;
  ghost = {};
}

inline void saveGhost() {
  if (!trial.elapsed || (ghost.lapMs && trial.elapsed >= ghost.lapMs)) return;
  recording.lapMs = trial.elapsed;
  recording.car = trial.carId;
  const size_t bytes = recording.size();
  if (!recording.valid(bytes)) return;
  if (storageReady && prefs.putBytes(GhostKeys[uint8_t(trial.courseId)], &recording, bytes) != bytes) return;
  ghost = recording;
  newGhost = true;
}

inline void loadChallengeBest() {
  uint32_t saved[2]{};
  if (storageReady && prefs.getBytesLength("sprintChal2") == sizeof(saved))
    prefs.getBytes("sprintChal2", saved, sizeof(saved));
  challengeBest = saved[0] == challengeKey() ? saved[1] : 0;
  challengeBestKey = challengeKey();
}

inline void loadRecords() {
  const auto car = uint8_t(selectedCar);
  record = storageReady ? prefs.getUInt(CourseRecords[car][uint8_t(selectedCourse)], 0) : 0;
  distanceRecord = storageReady ? prefs.getUInt(DistanceRecords[car], 0) : 0;
}

inline void garage() {
  if (buttons[B].pressed) { page = Choose; return; }
  const int adjust = int(buttons[RIGHT].pressed || buttons[DOWN].pressed) -
                     int(buttons[LEFT].pressed || buttons[UP].pressed);
  if (adjust) {
    pendingCar = Switchback::CarId((uint8_t(pendingCar) + Switchback::CarCount + adjust) % Switchback::CarCount);
    garageError = false;
  }
  if (!buttons[A].pressed) return;
  garageError = storageReady && pendingCar != selectedCar &&
    prefs.putUChar(CarKey, uint8_t(pendingCar)) != sizeof(uint8_t);
  if (garageError) return;
  selectedCar = pendingCar;
  loadRecords();
  page = Choose;
}

inline void restart(uint32_t now) {
  if (page == ChallengeRun) {
    endless.reset(challenge.seed, challenge.car);
    challengeArmed = false;
  } else if (page == Endurance) endless.reset(esp_random(), selectedCar);
  else {
    trial.reset(selectedCourse, selectedCar, Switchback::Layout::TimeTrial);
    recording = {};
  }
  audio = RaceAudio{};
  paused = queuedBoost = newRecord = newGhost = false;
  queuedDrive = 0;
  checkpointAt = clockAt = now;
}

inline void open(uint32_t now) {
  if (storageReady) {
    const uint8_t stored = prefs.getUChar(CarKey, 0);
    selectedCar = stored < Switchback::CarCount ? Switchback::CarId(stored) : Switchback::CarId::Classic;
  }
  loadRecords();
  page = Choose;
  radioError = false;
  restart(now);
  changeScreen(RACE_SCREEN);
}

inline void choose(uint32_t now) {
  if (buttons[B].pressed) { changeScreen(HOME); return; }
  const int step = int(buttons[DOWN].pressed) - int(buttons[UP].pressed);
  if (step) {
    selected = Mode((selected + ModeCount + step) % ModeCount);
    radioError = false;
  }
  if (selected == Solo || selected == Host) {
    const int adjust = int(buttons[RIGHT].pressed) - int(buttons[LEFT].pressed);
    if (adjust) {
      selectedCourse = Switchback::CourseId((uint8_t(selectedCourse) + Switchback::CourseCount + adjust) % Switchback::CourseCount);
      loadRecords();
      radioError = false;
    }
  }
  if (!buttons[A].pressed) return;
  if (selected == Garage) {
    pendingCar = selectedCar;
    garageError = false;
    page = GaragePage;
    return;
  }
  if (selected == Challenges) {
    enterCode = false;
    page = ChallengeMenu;
    return;
  }
  if (selected == Solo || selected == Endless) {
    page = selected == Solo ? TimeTrial : Endurance;
    if (page == TimeTrial) loadGhost();
    restart(now);
    return;
  }
  if (!BattleRadio::begin(Switchback::RacePacketSize)) { radioError = true; return; }
  match.open(selected == Host, esp_random(), consoleName, now, selectedCourse, selectedCar);
  sentAt = now - 150;
  page = Wireless;
}

inline void challenges(uint32_t now) {
  if (page == ChallengeMenu) {
    if (buttons[B].pressed) { page = Choose; return; }
    if (buttons[UP].pressed || buttons[DOWN].pressed) enterCode = !enterCode;
    if (!buttons[A].pressed) return;
    codeDigit = 0;
    invalidCode = false;
    if (enterCode) {
      for (uint8_t i = 0; i < Switchback::CodeLength; ++i) code[i] = '0';
      code[Switchback::CodeLength] = '\0';
    } else {
      const uint32_t seed = esp_random() & Switchback::CourseSeedMask;
      Switchback::writeCode({seed ? seed : 1, selectedCar}, code);
    }
    page = ChallengeCode;
    return;
  }
  if (buttons[B].pressed) { page = ChallengeMenu; return; }
  const int cursor = int(buttons[RIGHT].pressed) - int(buttons[LEFT].pressed);
  if (cursor) codeDigit = (codeDigit + Switchback::CodeLength + cursor) % Switchback::CodeLength;
  const int change = int(buttons[UP].pressed || buttons[UP].repeated) -
                     int(buttons[DOWN].pressed || buttons[DOWN].repeated);
  if (change) {
    const char *symbol = strchr(Switchback::CodeAlphabet, code[codeDigit]);
    const int digit = symbol ? int(symbol - Switchback::CodeAlphabet) : 0;
    code[codeDigit] = Switchback::CodeAlphabet[(digit + 32 + change) % 32];
    invalidCode = false;
  }
  if (!buttons[A].pressed) return;
  if (!Switchback::readCode(code, challenge)) {
    invalidCode = true;
    playSound(Sound::Error, now);
    return;
  }
  if (challengeBestKey != challengeKey()) loadChallengeBest();
  page = ChallengeRun;
  restart(now);
}

inline void solo(uint32_t now) {
  const bool shared = page == ChallengeRun;
  const bool survival = page == Endurance || shared;
  Switchback::Trial &car = survival ? endless.car : trial;
  if (shared && !challengeArmed) {
    clockAt = now;
    challengeArmed = !buttons[A].raw && !buttons[A].held;
    return;
  }
  if (paused || car.finished) {
    if (buttons[B].pressed) page = shared ? ChallengeCode : Choose;
    else if (car.finished && buttons[A].pressed) restart(now);
    else if (paused && buttons[UP].pressed) restart(now);
    else if (paused && (buttons[A].pressed || buttons[DOWN].pressed)) {
      paused = false;
      clockAt = now;
      playSound(Sound::Resume,now);
    }
    return;
  }
  if (buttons[DOWN].pressed) {
    paused=true;
    queuedBoost=false;
    queuedDrive=0;
    playSound(Sound::Pause,now);
    return;
  }
  queuedBoost |= buttons[UP].pressed;
  if (now - clockAt > 96) clockAt = now - 96;
  queuedDrive |= (buttons[LEFT].pressed ? 1 : 0) | (buttons[RIGHT].pressed ? 2 : 0) |
                 (buttons[A].pressed ? 4 : 0) | (buttons[B].pressed ? 8 : 0);
  const uint8_t held = (buttons[LEFT].held ? 1 : 0) | (buttons[RIGHT].held ? 2 : 0) |
                       (buttons[A].held ? 4 : 0) | (buttons[B].held ? 8 : 0);
  while (now - clockAt >= Switchback::RaceTickMs) {
    clockAt += Switchback::RaceTickMs;
    const uint8_t drive = held | queuedDrive;
    const Switchback::Input input{int(bool(drive & 2)) - int(bool(drive & 1)),
                                  bool(drive & 4), queuedBoost, bool(drive & 8)};
    queuedBoost = false;
    queuedDrive = 0;
    if (survival) endless.step(input, Switchback::RaceTickMs);
    else {
      trial.step(input, Switchback::RaceTickMs);
      recording.record(trial);
    }

    if (survival && car.finished) playSound(Sound::GameOver, now);
    else audio.update(car, now);
    if (survival && endless.gatePassed) {
      checkpointAt = now;
      playSound(Sound::Target, now);
    }
    if (!car.finished) continue;
    if (shared) {
      newRecord = endless.metres() > challengeBest;
      if (newRecord) {
        challengeBest = endless.metres();
        const uint32_t saved[] = {challengeBestKey, challengeBest};
        if (storageReady) prefs.putBytes("sprintChal2", saved, sizeof(saved));
      }
    } else if (survival) {
      newRecord = endless.metres() > distanceRecord;
      if (newRecord) {
        distanceRecord = endless.metres();
        if (storageReady) prefs.putUInt(DistanceRecords[uint8_t(car.carId)], distanceRecord);
      }
    } else {
      saveGhost();
      newRecord = trial.elapsed && (!record || trial.elapsed < record);
      if (newRecord) {
        record = trial.elapsed;
        if (storageReady) prefs.putUInt(CourseRecords[uint8_t(car.carId)][uint8_t(trial.courseId)], record);
      }
    }
    return;
  }
}

inline void closeWireless() {
  BattleRadio::stop();
  page = Choose;
}

inline void leave(uint32_t now) {
  auto &room=match.room;
  if (!room.room || room.phase==ConsoleRoom::Closed) { closeWireless(); return; }
  room.leaving=true;
  if (room.host) room.phase=ConsoleRoom::Closed;
  leavingAt=now;
  sentAt=now-150;
}

inline void wireless(uint32_t now) {
  auto &room=match.room;
  const auto previousPhase=room.phase;
  const uint8_t countdown=(room.countdown+9)/10;
  const bool wasPaused=match.race.paused;
  if (!room.leaving) {
    BattleRadio::Message packet;
    while (BattleRadio::poll(packet)) match.receive(packet.mac,packet.data,packet.length,now);

    switch (room.phase) {
      case ConsoleRoom::Lobby:
        if (buttons[B].pressed) leave(now);
        else if (buttons[A].pressed) room.action(now);
        break;
      case ConsoleRoom::Countdown:
      case ConsoleRoom::Closed:
        if (buttons[B].pressed) leave(now);
        break;
      case ConsoleRoom::Playing:
        if (match.race.paused && buttons[B].pressed) leave(now);
        else if (room.local<Switchback::MaxRacers) {
          auto &keys=match.controls[room.local];
          keys.held=(buttons[LEFT].held?1:0)|(buttons[RIGHT].held?2:0)|
            (buttons[A].held?4:0)|(buttons[B].held?8:0);
          if (!room.stalled(now)) {
            if (buttons[DOWN].pressed) ++keys.pause;
            if (buttons[UP].pressed && !match.race.paused) ++keys.boost;
          }
        }
        break;
      case ConsoleRoom::Finished:
        if (buttons[B].pressed) leave(now);
        else if (buttons[A].pressed) match.rematch(now);
        break;
    }
    if (page!=Wireless) return;
  }
  if (!room.leaving) {
    match.update(now);
    if (room.phase==ConsoleRoom::Countdown && (room.countdown+9)/10!=countdown)
      playSound(Sound::Ready,now);
    if (previousPhase!=ConsoleRoom::Playing && room.phase==ConsoleRoom::Playing) {
      audio=RaceAudio{};
      playSound(Sound::Start,now);
    }
    if (room.phase==ConsoleRoom::Playing && wasPaused!=match.race.paused)
      playSound(match.race.paused?Sound::Pause:Sound::Resume,now);
    if ((room.phase==ConsoleRoom::Playing || room.phase==ConsoleRoom::Finished)
        && !match.race.paused && !room.stalled(now) && room.local<Switchback::MaxRacers)
      audio.update(match.race.players[room.local].car,now);
  }

  // Shorter racing intervals than the card/coop games, staggered by seat token.
  const uint32_t period=room.leaving ? 65 : room.phase==ConsoleRoom::Playing ?
    (room.host ? 42 : 32+room.token%11) : room.period();
  if (room.room && now-sentAt>=period &&
      (room.host || room.phase!=ConsoleRoom::Closed || room.leaving)) {
    uint8_t packet[Switchback::RacePacketSize];
    match.write(packet);
    if (BattleRadio::sendRaw(room.host?nullptr:room.hostMac,packet,sizeof(packet))) sentAt=now;
  }
  if (room.leaving && now-leavingAt>=400) closeWireless();
}

inline void handle(uint32_t now) {
  if (page==Choose) choose(now);
  else if (page==GaragePage) garage();
  else if (page==ChallengeMenu || page==ChallengeCode) challenges(now);
  else if (page==TimeTrial || page==Endurance || page==ChallengeRun) solo(now);
  else wireless(now);
}
} // namespace SwitchbackApp
