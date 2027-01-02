#pragma once
#include "ConsoleRoom.h"
#include "PongGame.h"

namespace PongApp {
static_assert(Pong::SnapshotSize <= ConsoleRoom::DATA_SIZE, "Pong snapshot fits in the room");
Pong::Game match;
ConsoleRoom::Room room;
uint32_t tickAt = 0, sentAt = 0, leavingAt = 0;
bool inRoom = false, joining = false, radioError = false;

void open() {
  inRoom = joining = radioError = false;
  changeScreen(PONG_SCREEN);
}

void handle(uint32_t now) {
  if (!inRoom) {
    if (buttons[B].pressed) { changeScreen(HOME); return; }
    if (buttons[UP].pressed || buttons[DOWN].pressed) {
      joining = !joining;
      playSound(Sound::Navigate, now);
    }
    if (buttons[A].pressed) {
      radioError = !BattleRadio::begin(ConsoleRoom::PACKET_SIZE);
      if (radioError) { playSound(Sound::Error, now); return; }
      room.open(!joining, esp_random(), consoleName, now, "PG01", 2);
      match = {};
      inRoom = true;
      sentAt = now - 130;
    }
    return;
  }

  BattleRadio::Message packet;
  while (BattleRadio::poll(packet)) {
    const bool state = !room.host && packet.length == ConsoleRoom::PACKET_SIZE &&
      packet.data[12] == ConsoleRoom::HostState &&
      (packet.data[13] == ConsoleRoom::Playing || packet.data[13] == ConsoleRoom::Finished);
    Pong::Game next;
    if (state && (!next.decode(packet.data + ConsoleRoom::PAYLOAD) ||
        next.finished() != (packet.data[13] == ConsoleRoom::Finished))) continue;
    if (room.receive(packet.mac, packet.data, packet.length, now) && state) {
      if (match.score[0] != next.score[0] || match.score[1] != next.score[1])
        playSound(next.finished() ? Sound::Win : Sound::Target, now);
      match = next;
    }
  }

  room.update(now);
  if (!room.leaving && ((buttons[B].pressed && room.phase != ConsoleRoom::Playing) ||
      (buttons[B].held && now - buttons[B].heldAt >= 550))) {
    room.leaving = true;
    leavingAt = now;
    sentAt = now - 130;
    if (room.host) room.phase = ConsoleRoom::Closed;
  }
  if (room.leaving && (room.room == 0 || now - leavingAt >= 240)) {
    BattleRadio::stop();
    inRoom = false;
    return;
  }

  if (buttons[A].pressed && !room.leaving) room.action(now);
  if (room.startEvent) {
    room.startEvent = false;
    match = {};
    tickAt = now;
    playSound(Sound::Start, now);
  }
  if (room.phase == ConsoleRoom::Playing && room.local < room.capacity) {
    const int movement = int(buttons[DOWN].held) - int(buttons[UP].held);
    room.inputs[room.local][0] = movement < 0 ? 2 : movement;
    if (room.host) {
      if (room.stalled(now)) tickAt = now;
      if (now - tickAt > 64) tickAt = now - 64;
      while (now - tickAt >= 16 && !match.finished()) {
        tickAt += 16;
        const uint8_t guest = room.inputs[1][0];
        const auto event = match.step(movement, guest == 2 ? -1 : guest == 1 ? 1 : 0);
        if (event != Pong::None) playSound(event == Pong::Bounce ? Sound::Bounce :
                                          match.finished() ? Sound::Win : Sound::Target, now);
      }
      if (match.finished()) room.phase = ConsoleRoom::Finished;
      match.encode(room.snapshot);
    }
  }

  const auto interval = room.phase == ConsoleRoom::Playing ? 32u : room.period();
  if (room.room && now - sentAt >= interval) {
    uint8_t data[ConsoleRoom::PACKET_SIZE];
    room.write(data);
    if (BattleRadio::sendRaw(room.host ? nullptr : room.hostMac, data, sizeof(data))) sentAt = now;
  }
}
}
