#pragma once
#include "SwitchbackLink.h"
#include "SwitchbackEndless.h"

namespace SwitchbackApp {
constexpr char RecordKey[] = "railBest";
constexpr char DistanceKey[] = "railEndless";
constexpr char CarKey[] = "sprintCar";
// Revised solo circuits have their own records. The earlier times remain in flash.
constexpr const char *CourseRecords[][Switchback::CourseCount] = {
  {RecordKey, "cliffBest2", "floodBest2"},
  {"railVector", "cliffVector2", "floodVector2"},
  {"railRocket", "cliffRocket2", "floodRocket2"},
  {"railRally", "cliffRally2", "floodRally2"},
};
constexpr const char *DistanceRecords[] = {DistanceKey, "endVector", "endRocket", "endRally"};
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

enum Mode : uint8_t { Solo, Endless, Host, Join, Garage, ModeCount };
enum Page : uint8_t { Choose, TimeTrial, Endurance, Wireless, GaragePage };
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
  if (page == Endurance) endless.reset(esp_random(), selectedCar);
  else trial.reset(selectedCourse, selectedCar, Switchback::Layout::TimeTrial);
  audio = RaceAudio{};
  paused = queuedBoost = newRecord = false;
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
  if (selected == Solo || selected == Endless) {
    page = selected == Solo ? TimeTrial : Endurance;
    restart(now);
    return;
  }
  if (!BattleRadio::begin(Switchback::RacePacketSize)) { radioError = true; return; }
  match.open(selected == Host, esp_random(), consoleName, now, selectedCourse, selectedCar);
  sentAt = now - 150;
  page = Wireless;
}

inline void solo(uint32_t now) {
  const bool survival = page == Endurance;
  Switchback::Trial &car = survival ? endless.car : trial;
  if (paused || car.finished) {
    if (buttons[B].pressed) page = Choose;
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
    playSound(Sound::Pause,now);
    return;
  }
  queuedBoost |= buttons[UP].pressed;
  if (now - clockAt > 96) clockAt = now - 96;
  const int steer = int(buttons[RIGHT].held) - int(buttons[LEFT].held);
  while (now - clockAt >= Switchback::RaceTickMs) {
    clockAt += Switchback::RaceTickMs;
    const Switchback::Input input{steer, buttons[A].held, queuedBoost, buttons[B].held};
    queuedBoost = false;
    if (survival) endless.step(input, Switchback::RaceTickMs);
    else trial.step(input, Switchback::RaceTickMs);

    if (survival && car.finished) playSound(Sound::GameOver, now);
    else audio.update(car, now);
    if (survival && endless.gatePassed) {
      checkpointAt = now;
      playSound(Sound::Target, now);
    }
    if (!car.finished) continue;
    if (survival) {
      newRecord = endless.metres() > distanceRecord;
      if (newRecord) {
        distanceRecord = endless.metres();
        if (storageReady) prefs.putUInt(DistanceRecords[uint8_t(car.carId)], distanceRecord);
      }
    } else {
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
  else if (page==TimeTrial || page==Endurance) solo(now);
  else wireless(now);
}
} // namespace SwitchbackApp
