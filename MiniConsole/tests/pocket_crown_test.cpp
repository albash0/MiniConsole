#include "../PocketCrown.h"
#include <cassert>
#include <cstdio>

using namespace PocketCrown;

constexpr uint8_t macs[6][6] = {
  {2, 0, 0, 0, 0, 1}, {2, 0, 0, 0, 0, 2}, {2, 0, 0, 0, 0, 3},
  {2, 0, 0, 0, 0, 4}, {2, 0, 0, 0, 0, 5}, {2, 0, 0, 0, 0, 6},
};
constexpr char labels[6][NAME_SIZE] = {"Console 1", "Cyan", "Mint", "Topaz", "Rose", "Sixth"};

struct Network {
  Session host, guests[5];
  uint32_t now = 0;
  bool sixthProbing = false;

  Network() {
    host.open(true, 101, labels[0], now);
    for (int i = 0; i < 5; ++i) guests[i].open(false, 200 + i, labels[i + 1], now);
  }

  void tick(int missing = -1) {
    now += STEP_MS;
    uint8_t message[PACKET_SIZE];
    host.write(message);
    for (int i = 0; i < 5; ++i) {
      if (i == missing || (i == 4 && !sixthProbing)) continue;
      guests[i].receive(macs[0], message, sizeof(message), now);
      guests[i].update(now);
      if (!guests[i].room) continue;
      uint8_t input[PACKET_SIZE];
      guests[i].write(input);
      bool accepted = host.receive(macs[i + 1], input, sizeof(input), now);
      if (i == 4) assert(!accepted);
    }
    host.update(now);
  }

  void advance(int frames, int missing = -1) {
    for (int i = 0; i < frames; ++i) tick(missing);
  }
};

int main() {
  Network network;
  network.sixthProbing = true;
  network.advance(3);
  Session &host = network.host;
  assert(host.players() == PLAYERS && host.phase == Lobby);
  for (int i = 0; i < 4; ++i) {
    Session &guest = network.guests[i];
    assert(guest.local == i + 1 && guest.room == host.room && guest.players() == PLAYERS);
    for (int j = 0; j < PLAYERS; ++j) assert(!strcmp(guest.seats[j].name, labels[j]));
  }
  assert(network.guests[4].local == NO_PLAYER);

  uint8_t input[PACKET_SIZE];
  Session &first = network.guests[0];
  first.write(input);
  assert(!host.receive(macs[1], input, sizeof(input) - 1, network.now));
  assert(!host.receive(macs[5], input, sizeof(input), network.now));
  assert(host.receive(macs[1], input, sizeof(input), network.now));
  assert(!host.receive(macs[1], input, sizeof(input), network.now));
  input[0] = 0;
  assert(!host.receive(macs[1], input, sizeof(input), network.now));

  host.toggleReady();
  for (int i = 0; i < 3; ++i) network.guests[i].toggleReady();
  network.advance(80);
  assert(host.phase == Lobby);
  network.guests[3].toggleReady();
  network.advance(2);
  assert(host.phase == Countdown && first.phase == Countdown);
  network.advance(75);
  assert(host.phase == Playing && first.phase == Playing && host.arena.carrier == NO_PLAYER);

  // Inputs travel from a guest all the way to the host. The runner is slot 1.
  first.held[first.local] = Down | Left;
  network.advance(4);
  assert(host.arena.runner[1].x < 143 * UNIT && host.arena.runner[1].y > 36 * UNIT);
  first.held[first.local] = 0;
  host.held[0] = Down;
  network.advance(11);
  host.held[0] = 0;
  assert(host.arena.carrier == 0);
  const uint16_t beforeFreeze = host.arena.runner[0].held;
  network.advance(20, 2);
  assert(host.stalled(network.now) && first.stalled(network.now));
  const uint16_t frozenScore = host.arena.runner[0].held;
  assert(frozenScore > beforeFreeze);
  network.advance(30, 2);
  assert(host.arena.runner[0].held == frozenScore);
  network.advance(4);
  assert(!host.stalled(network.now) && host.arena.runner[0].held > frozenScore);
  network.advance(WIN_TICKS);
  assert(host.phase == Finished && first.phase == Finished && host.arena.runner[0].held == WIN_TICKS);
  for (int i = 0; i < 4; ++i) {
    const Session &guest = network.guests[i];
    assert(guest.phase == Finished && guest.arena.carrier == 0 && guest.arena.runner[0].held == WIN_TICKS);
  }

  Arena arena;
  arena.reset();
  arena.carrier = 1;
  arena.runner[0] = arena.runner[1] = {100 * UNIT, 45 * UNIT, 0};
  uint8_t idle[PLAYERS]{};
  assert(!arena.step(idle, 2) && arena.carrier == 0 && arena.runner[1].held == 1);
  for (int i = 0; i < 15; ++i) assert(!arena.step(idle, 2) && arena.carrier == 0);
  assert(!arena.step(idle, 2) && arena.carrier == 1 && arena.runner[0].held == 16);

  Network interrupted;
  interrupted.advance(3);
  interrupted.host.toggleReady();
  for (int i = 0; i < 4; ++i) interrupted.guests[i].toggleReady();
  interrupted.advance(2);
  interrupted.advance(65, 2);
  assert(interrupted.host.phase == Lobby && interrupted.host.players() == 4);
  interrupted.advance(3);
  assert(interrupted.guests[2].local == 3 && !interrupted.guests[2].localReady);
  interrupted.guests[2].toggleReady();
  interrupted.advance(80);
  assert(interrupted.host.phase == Playing);
  interrupted.guests[1].leaving = true;
  interrupted.advance(2);
  assert(interrupted.host.phase == Closed && interrupted.guests[0].phase == Closed);
  puts("Pocket Crown: five seats, name sync, full room, replay rejection, countdown, steering, tagging, scoring, recovery and exit passed.");
}
