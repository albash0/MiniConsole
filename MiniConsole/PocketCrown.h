#pragma once
#include <stdint.h>
#include <string.h>
#include "BlockBattle.h"

namespace PocketCrown {
constexpr uint8_t PLAYERS = 5, ALL_PLAYERS = (1 << PLAYERS) - 1;
constexpr uint8_t NAME_SIZE = 11, NO_PLAYER = PLAYERS;
constexpr uint8_t PACKET_SIZE = 128, SLOT_SIZE = 19, ROSTER = 20;
static_assert(ROSTER + PLAYERS * SLOT_SIZE <= PACKET_SIZE, "Crown roster must fit in one packet");
constexpr int WIDTH = 220, HEIGHT = 94, UNIT = 8;
constexpr uint32_t STEP_MS = 40, STALE_MS = 550, LOST_MS = 6500;
constexpr uint16_t WIN_TICKS = 15000 / STEP_MS;
enum Phase : uint8_t { Lobby, Countdown, Playing, Finished, Closed };
enum Direction : uint8_t { Up = 1, Right = 2, Down = 4, Left = 8 };
enum FrameType : uint8_t { HostState = 1, GuestInput };

inline bool validName(const char *name) {
  for (int i = 0; i < NAME_SIZE; ++i) {
    const char ch = name[i];
    if (!ch) return i > 0;
    if (!((ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z') ||
          (ch >= '0' && ch <= '9') || ch == ' ' || ch == '-' || ch == '_')) return false;
  }
  return false;
}

struct Runner {
  int16_t x = 0, y = 0;
  uint16_t held = 0;
};

struct Arena {
  Runner runner[PLAYERS];
  uint8_t carrier = NO_PLAYER, grace = 0;

  void reset() {
    constexpr uint8_t spawn[PLAYERS][2] = {{110, 12}, {143, 36}, {130, 75}, {90, 75}, {77, 36}};
    for (int i = 0; i < PLAYERS; ++i) runner[i] = {int16_t(spawn[i][0] * UNIT), int16_t(spawn[i][1] * UNIT), 0};
    carrier = NO_PLAYER;
    grace = 0;
  }

  static int32_t distance(const Runner &a, const Runner &b) {
    const int32_t dx = a.x - b.x, dy = a.y - b.y;
    return dx * dx + dy * dy;
  }

  static int16_t bound(int pos, int extent) {
    if (pos < 6 * UNIT) return 6 * UNIT;
    return pos > (extent - 6) * UNIT ? (extent - 6) * UNIT : pos;
  }

  bool step(const uint8_t *directions, uint8_t priority) {
    for (int i = 0; i < PLAYERS; ++i) {
      int dx = bool(directions[i] & Right) - bool(directions[i] & Left);
      int dy = bool(directions[i] & Down) - bool(directions[i] & Up);
      int speed = (i == carrier) ? 20 : 28;
      if (dx && dy) speed = speed * 181 / 256;
      runner[i].x = bound(runner[i].x + dx * speed, WIDTH);
      runner[i].y = bound(runner[i].y + dy * speed, HEIGHT);
    }
    if (carrier != NO_PLAYER && ++runner[carrier].held >= WIN_TICKS) return true;
    if (grace) { --grace; return false; }
    const Runner target = carrier == NO_PLAYER ? Runner{WIDTH * UNIT / 2, HEIGHT * UNIT / 2, 0} : runner[carrier];
    int32_t nearest = (10 * UNIT) * (10 * UNIT) + 1;
    uint8_t next = NO_PLAYER;
    for (int i = 0; i < PLAYERS; ++i) {
      uint8_t id = (priority + i) % PLAYERS;
      if (id == carrier) continue;
      int32_t d = distance(runner[id], target);
      if (d < nearest) { nearest = d; next = id; }
    }
    if (next != NO_PLAYER) { carrier = next; grace = 15; }
    return false;
  }
};

struct Seat {
  uint32_t token = 0, sequence = 0, heard = 0;
  uint8_t mac[6]{};
  char name[NAME_SIZE]{};
};

struct Session {
  Seat seats[PLAYERS];
  Arena arena;
  uint32_t room = 0, token = 0, sequence = 0, hostSequence = 0;
  uint32_t heard = 0, selectedAt = 0, deadline = 0, stepAt = 0;
  uint8_t hostMac[6]{}, held[PLAYERS]{}, readyMask = 0, local = NO_PLAYER, countdown = 0;
  char name[NAME_SIZE]{};
  Phase phase = Lobby;
  bool host = false, frozen = false, localReady = false, leaving = false;

  void open(bool hosting, uint32_t id, const char *label, uint32_t now) {
    *this = Session{};
    host = hosting;
    token = id ? id : 1;
    heard = stepAt = now;
    memcpy(name, label, NAME_SIZE);
    if (host) {
      room = token;
      local = 0;
      seats[0].token = token;
      memcpy(seats[0].name, name, NAME_SIZE);
    }
  }

  uint8_t players() const {
    uint8_t count = 0;
    for (const Seat &seat : seats) if (seat.token) ++count;
    return count;
  }

  void toggleReady() {
    if (phase != Lobby || local == NO_PLAYER) return;
    localReady = !localReady;
    if (host) readyMask ^= 1;
  }

  void write(uint8_t *data) {
    memset(data, 0, PACKET_SIZE);
    memcpy(data, "PC01", 4);
    BlockBattle::put32(data + 4, room);
    BlockBattle::put32(data + 8, ++sequence);
    data[12] = host ? HostState : GuestInput;
    if (!host) {
      data[13] = (localReady ? 1 : 0) | (leaving ? 2 : 0);
      data[14] = local < PLAYERS ? held[local] : 0;
      BlockBattle::put32(data + 16, token);
      memcpy(data + ROSTER, name, NAME_SIZE);
      return;
    }
    data[13] = phase;
    data[14] = readyMask;
    data[15] = frozen;
    data[16] = arena.carrier;
    data[17] = countdown;
    for (int i = 0; i < PLAYERS; ++i) {
      uint8_t *row = data + ROSTER + i * SLOT_SIZE;
      BlockBattle::put32(row, seats[i].token);
      memcpy(row + 4, seats[i].name, NAME_SIZE);
      row[15] = arena.runner[i].x / UNIT;
      row[16] = arena.runner[i].y / UNIT;
      row[17] = arena.runner[i].held;
      row[18] = arena.runner[i].held >> 8;
    }
  }

  void remove(uint8_t slot) {
    seats[slot] = Seat{};
    held[slot] = 0;
    readyMask &= ~(1 << slot);
    if (phase == Countdown) { phase = Lobby; countdown = 0; }
  }

  bool guestPacket(const uint8_t *mac, const uint8_t *data, uint32_t seq, uint32_t now) {
    uint32_t guest = BlockBattle::get32(data + 16);
    if (!guest || guest == token || data[13] > 3 || data[14] > 15 || phase == Closed) return false;
    uint8_t slot = 1;
    for (; slot < PLAYERS; ++slot) {
      if (seats[slot].token && !memcmp(seats[slot].mac, mac, 6)) break;
      if (seats[slot].token == guest) return false;
    }
    if (slot == PLAYERS) {
      if (phase != Lobby || (data[13] & 2) || !validName(reinterpret_cast<const char *>(data + ROSTER))) return false;
      for (slot = 1; slot < PLAYERS && seats[slot].token; ++slot) {}
      if (slot == PLAYERS) return false;
      Seat &seat = seats[slot];
      seat.token = guest;
      memcpy(seat.mac, mac, 6);
      memcpy(seat.name, data + ROSTER, NAME_SIZE);
      seat.sequence = seq - 1;
    }
    Seat &seat = seats[slot];
    if (seat.token != guest || int32_t(seq - seat.sequence) <= 0) return false;
    seat.sequence = seq;
    seat.heard = now;
    if (data[13] & 2) {
      if (phase == Playing) phase = Closed;
      else if (phase != Finished) remove(slot);
      return true;
    }
    held[slot] = data[14];
    const uint8_t bit = 1 << slot;
    readyMask = (readyMask & ~bit) | ((data[13] & 1) ? bit : 0);
    return true;
  }

  bool hostPacket(const uint8_t *mac, const uint8_t *data, uint32_t id, uint32_t seq, uint32_t now) {
    uint8_t newPhase = data[13], slot = NO_PLAYER, populated = 0;
    if (newPhase > Closed || data[14] > ALL_PLAYERS || data[15] > 1 ||
        data[16] > NO_PLAYER || data[17] > 30 || (newPhase == Finished && data[16] == NO_PLAYER)) return false;
    if (room) {
      if (id != room || memcmp(hostMac, mac, 6) || int32_t(seq - hostSequence) <= 0 || phase == Closed) return false;
    } else if (newPhase != Lobby) return false;

    for (int i = 0; i < PLAYERS; ++i) {
      const uint8_t *row = data + ROSTER + i * SLOT_SIZE;
      uint32_t member = BlockBattle::get32(row);
      if (member) {
        if (!validName(reinterpret_cast<const char *>(row + 4))) return false;
        populated |= 1 << i;
      }
      if (member == token) {
        if (i == 0 || slot != NO_PLAYER) return false;
        slot = i;
      }
      if (row[15] > WIDTH || row[16] > HEIGHT || (row[17] | (row[18] << 8)) > WIN_TICKS) return false;
    }
    if (BlockBattle::get32(data + ROSTER) != id || (data[14] & ~populated) ||
        (newPhase != Lobby && slot == NO_PLAYER) ||
        ((newPhase == Countdown || newPhase == Playing || newPhase == Finished) && populated != ALL_PLAYERS)) return false;
    if (!room) {
      if (populated == ALL_PLAYERS) return false;
      room = id;
      selectedAt = now;
      memcpy(hostMac, mac, 6);
    }
    if (slot == NO_PLAYER) localReady = false;
    local = slot;
    phase = Phase(newPhase);
    hostSequence = seq;
    heard = now;
    readyMask = data[14];
    frozen = data[15];
    countdown = data[17];
    arena.carrier = data[16];
    for (int i = 0; i < PLAYERS; ++i) {
      const uint8_t *row = data + ROSTER + i * SLOT_SIZE;
      seats[i].token = BlockBattle::get32(row);
      memcpy(seats[i].name, row + 4, NAME_SIZE);
      arena.runner[i] = {int16_t(row[15] * UNIT), int16_t(row[16] * UNIT), uint16_t(row[17] | (row[18] << 8))};
    }
    return true;
  }

  bool receive(const uint8_t *mac, const uint8_t *data, uint8_t length, uint32_t now) {
    if (length != PACKET_SIZE || memcmp(data, "PC01", 4)) return false;
    uint32_t id = BlockBattle::get32(data + 4), seq = BlockBattle::get32(data + 8);
    if (!id) return false;
    if (host) return id == room && data[12] == GuestInput && guestPacket(mac, data, seq, now);
    return data[12] == HostState && hostPacket(mac, data, id, seq, now);
  }

  bool stalled(uint32_t now) const {
    return frozen || (!host && room && phase == Playing && now - heard >= STALE_MS);
  }

  void update(uint32_t now) {
    if (!host) {
      if (!room) return;
      if (phase == Lobby && (now - heard >= 2500 || (local == NO_PLAYER && now - selectedAt >= 2500))) {
        char label[NAME_SIZE];
        memcpy(label, name, NAME_SIZE);
        open(false, token, label, now);
      } else if ((phase == Playing || phase == Countdown) && now - heard >= LOST_MS) {
        phase = Closed;
      }
      return;
    }
    if (phase == Lobby || phase == Countdown) {
      for (uint8_t i = 1; i < PLAYERS; ++i)
        if (seats[i].token && now - seats[i].heard >= 2500) remove(i);
      if (phase == Lobby && readyMask == ALL_PLAYERS) {
        phase = Countdown;
        countdown = 30;
        deadline = now + 3000;
      }
      if (phase == Countdown) {
        if (readyMask != ALL_PLAYERS) { phase = Lobby; countdown = 0; }
        else if (int32_t(now - deadline) >= 0) {
          arena.reset();
          phase = Playing;
          countdown = 0;
          stepAt = now;
        } else countdown = (deadline - now + 99) / 100;
      }
      return;
    }
    if (phase != Playing) return;
    frozen = false;
    for (uint8_t i = 1; i < PLAYERS; ++i) {
      uint32_t age = now - seats[i].heard;
      if (age >= LOST_MS) { phase = Closed; return; }
      if (age >= STALE_MS) frozen = true;
    }
    if (frozen) { stepAt = now; return; }
    if (now - stepAt < STEP_MS) return;
    if (now - stepAt >= 3 * STEP_MS) stepAt = now - STEP_MS;
    stepAt += STEP_MS;
    if (arena.step(held, token % PLAYERS)) phase = Finished;
  }
};
}
