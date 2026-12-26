#pragma once
#include "SwitchbackLink.h"

namespace SwitchbackApp {
constexpr char RecordKey[] = "railBest";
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

enum Mode : uint8_t { Solo, Host, Join, ModeCount };
enum Page : uint8_t { Choose, TimeTrial, Wireless };
Mode selected = Solo;
Page page = Choose;

Switchback::Trial trial;
Switchback::RaceSession match;
RaceAudio audio;
uint32_t clockAt = 0, record = 0, sentAt = 0, leavingAt = 0;
bool paused = false, queuedBoost = false, bestLap = false, radioError = false;

inline void restart(uint32_t now) {
  trial = Switchback::Trial{};
  audio=RaceAudio{};
  paused = queuedBoost = bestLap = false;
  clockAt = now;
}

inline void open(uint32_t now) {
  record = storageReady ? prefs.getUInt(RecordKey, 0) : 0;
  page = Choose;
  radioError = false;
  restart(now);
  changeScreen(RACE_SCREEN);
}

inline void choose(uint32_t now) {
  if (buttons[B].pressed) { changeScreen(HOME); return; }
  const int step = int(buttons[DOWN].pressed || buttons[RIGHT].pressed) -
                   int(buttons[UP].pressed || buttons[LEFT].pressed);
  if (step) {
    selected = Mode((selected + ModeCount + step) % ModeCount);
    radioError = false;
  }
  if (!buttons[A].pressed) return;
  if (selected == Solo) { page = TimeTrial; restart(now); return; }
  if (!BattleRadio::begin(Switchback::RacePacketSize)) { radioError = true; return; }
  match.open(selected == Host, esp_random(), consoleName, now);
  sentAt = now - 150;
  page = Wireless;
}

inline void solo(uint32_t now) {
  if (paused || trial.finished) {
    if (buttons[B].pressed) page = Choose;
    else if (trial.finished && buttons[A].pressed) restart(now);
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
    trial.step({steer,buttons[A].held,queuedBoost,buttons[B].held},Switchback::RaceTickMs);
    audio.update(trial,now);
    queuedBoost = false;
    if (!trial.finished) continue;
    bestLap = trial.elapsed && (!record || trial.elapsed < record);
    if (bestLap) {
      record = trial.elapsed;
      if (storageReady) prefs.putUInt(RecordKey, record);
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
  else if (page==TimeTrial) solo(now);
  else wireless(now);
}
} // namespace SwitchbackApp
