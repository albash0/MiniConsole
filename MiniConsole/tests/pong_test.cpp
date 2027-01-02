#include "../PongGame.h"
#include "../ConsoleRoom.h"
#include <cassert>
#include <cstdio>

int main() {
  Pong::Game hostGame, view;
  for (int i = 0; i < 38; ++i) hostGame.step(0, 0);
  assert(hostGame.vx > 0);
  hostGame.x = (Pong::Width - Pong::Face - 1) * Pong::Scale;
  hostGame.y = Pong::Center * Pong::Scale;
  hostGame.vy = 0;
  assert(hostGame.step(0, 0) == Pong::Bounce && hostGame.vx < 0);
  for (int score = 0; score < Pong::MaxScore; ++score) {
    hostGame.serve = 0;
    hostGame.vx = 65;
    hostGame.x = Pong::Width * Pong::Scale - 1;
    assert(hostGame.step(0, 0) == Pong::Point);
  }
  assert(hostGame.finished() && hostGame.score[0] == 7);
  uint8_t data[ConsoleRoom::PACKET_SIZE];
  hostGame.encode(data);
  assert(view.decode(data) && view.score[0] == 7);
  data[5] = 255;
  assert(!view.decode(data));

  ConsoleRoom::Room host, guest, third;
  constexpr uint8_t hostMac[] = {1, 2, 3, 4, 5, 6}, guestMac[] = {7, 8, 9, 10, 11, 12};
  host.open(true, 12, "Host", 0, "PG01", 2);
  guest.open(false, 25, "Guest", 0, "PG01", 2);
  third.open(false, 80, "Third", 0, "PG01", 2);
  host.write(data);
  assert(guest.receive(hostMac, data, sizeof(data), 10));
  assert(third.receive(hostMac, data, sizeof(data), 10));
  guest.write(data);
  assert(host.receive(guestMac, data, sizeof(data), 20));
  third.write(data);
  assert(!host.receive(hostMac, data, sizeof(data), 25));
  host.write(data);
  assert(guest.receive(hostMac, data, sizeof(data), 30) && guest.local == 1);
  guest.action(40);
  guest.write(data);
  assert(host.receive(guestMac, data, sizeof(data), 40) && host.canStart());
  host.action(40);
  guest.write(data);
  assert(host.receive(guestMac, data, sizeof(data), 3040));
  host.update(3040);
  assert(host.phase == ConsoleRoom::Playing && host.startEvent);
  hostGame.encode(host.snapshot);
  host.phase = ConsoleRoom::Finished;
  host.write(data);
  assert(guest.receive(hostMac, data, sizeof(data), 3050) && view.decode(guest.snapshot));
  host.action(3060);
  host.write(data);
  assert(guest.receive(hostMac, data, sizeof(data), 3060) && guest.phase == ConsoleRoom::Lobby && !guest.localReady);
  puts("Pong: serves, paddle bounce, seven-point scoring, two seats, snapshots and rematch passed.");
}
