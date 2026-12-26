#include "../SwitchbackLink.h"
#include "../SwitchbackEndless.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>

using namespace Switchback;

static Trial onStraight(CarId car, float x, float speed = 0) {
  Trial result;
  result.reset(CourseId::RailYard, car);
  result.car = {x, 600};
  result.speed = speed;
  return result;
}

static void handling() {
  Trial classic = onStraight(CarId::Classic, 140);
  Trial vector = onStraight(CarId::Vector, 140);
  Trial rocket = onStraight(CarId::Rocket, 140);
  Trial rally = onStraight(CarId::Rally, 140);
  const Trial *cars[] = {&classic, &vector, &rocket, &rally};

  for (int tick = 0; tick < 24; ++tick) {
    for (auto *car : {&classic, &vector, &rocket, &rally}) car->step({0, true});
  }
  assert(rally.speed > vector.speed && vector.speed > classic.speed && classic.speed > rocket.speed);

  for (int tick = 0; tick < 100; ++tick)
    for (auto *car : {&classic, &vector, &rocket, &rally}) car->drive({0, true}, 16);
  for (const auto *car : cars) assert(car->speed == carSpec(car->carId).topSpeed);
  assert(rocket.speed > classic.speed && classic.speed > vector.speed);

  for (int tick = 0; tick < 10; ++tick) {
    for (auto *car : {&classic, &vector, &rocket, &rally}) {
      car->speed = 140;
      car->drive({1, true}, 16);
    }
  }
  assert(vector.heading > rally.heading && rally.heading > classic.heading && classic.heading > rocket.heading);
  assert(vector.travel > classic.travel && classic.travel > rocket.travel);
}

static void shoulders() {
  Trial graze = onStraight(CarId::Classic, 161.3f, TopSpeed);
  Trial old = graze;
  old.legacyEdge = true;
  graze.step({0,true});
  old.step({0,true});
  assert(graze.offRoad && !graze.bumpMs && graze.car.x > 161.f);
  assert(graze.speed > TopSpeed * 0.98f && old.speed < TopSpeed * 0.65f);

  Trial classic = onStraight(CarId::Classic, 178, TopSpeed);
  Trial rally = onStraight(CarId::Rally, 178, TopSpeed);
  const float startSpeed = classic.speed;
  classic.step({0,true});
  rally.step({0,true});
  const float classicFirst = classic.speed;
  assert(classicFirst > startSpeed * 0.95f && classic.car.x == 178 && !classic.bumpMs);
  for (int i = 0; i < 30; ++i) {
    classic.step({0,true});
    rally.step({0,true});
  }
  assert(classic.speed < classicFirst - 15 && classic.speed > 70 && rally.speed > classic.speed + 10);
  classic.car.x = 140;
  const float returning = classic.speed;
  classic.step({0,true});
  assert(!classic.offRoad && classic.speed > returning);

  Trial stopped = onStraight(CarId::Classic, 178);
  for (int i = 0; i < 90; ++i) stopped.step({0,true});
  assert(stopped.offRoad && stopped.speed > 55 && stopped.car.y < 550 && !stopped.bumpMs);
  for (int i = 0; i < 45 && stopped.offRoad; ++i) stopped.step({-1,true});
  assert(!stopped.offRoad);

  Trial boundary = onStraight(CarId::Classic, 179, TopSpeed);
  boundary.travel = boundary.heading = 1.5707963f;
  boundary.step({0,true});
  assert(boundary.bumpMs && boundary.speed > TopSpeed * 0.78f && boundary.speed < TopSpeed * 0.90f && boundary.car.x <= 180.01f);

  Trial line = onStraight(CarId::Classic, 178, 150);
  line.car.y = Start.y + 1;
  line.step({0,true});
  assert(line.started && line.offRoad);

  EndlessRun run;
  run.reset(8, CarId::Rally);
  run.car.car = {30.f, 0};
  run.car.speed = carSpec(CarId::Rally).topSpeed;
  run.step({0,true}, 16);
  assert(run.car.carId == CarId::Rally && run.car.offRoad && run.car.car.x == 30 && run.car.speed > 164);
  std::printf("Edge touch retains %.1f%% speed versus %.1f%% before; sustained dirt Classic %.1f / Rally %.1f.\n",
              100*graze.speed/TopSpeed, 100*old.speed/TopSpeed, returning, rally.speed);
}

static void wirelessCars() {
  RaceSession host, guest;
  const uint8_t hostMac[6]{2,0,0,0,0,1}, guestMac[6]{2,0,0,0,0,2};
  uint8_t packet[RacePacketSize];
  host.open(true, 100, "Host", 500, CourseId::RailYard, CarId::Rocket);
  guest.open(false, 200, "Guest", 500, CourseId::RailYard, CarId::Rally);
  auto exchange = [&](uint32_t now, bool oldGuest = false) {
    host.write(packet);
    assert(guest.receive(hostMac, packet, sizeof(packet), now));
    guest.write(packet);
    if (oldGuest) {
      packet[ConsoleRoom::PAYLOAD + ShoulderInput] = 0;
      BlockBattle::put32(packet + RacePacketSize - 4, BlockBattle::crc(packet, RacePacketSize - 4));
    }
    assert(host.receive(guestMac, packet, sizeof(packet), now));
  };
  exchange(510);
  exchange(520);
  exchange(530);
  assert(guest.carProtocol && guest.cars[0] == CarId::Rocket && guest.cars[1] == CarId::Rally);
  guest.room.action(535);
  exchange(540);
  assert(host.room.canStart());
  host.room.action(550);
  exchange(3400);
  host.update(3550);
  exchange(3551);
  assert(host.race.players[0].car.carId == CarId::Rocket && host.race.players[1].car.carId == CarId::Rally);
  assert(guest.localView.carId == CarId::Rally && !guest.localView.legacyEdge);
  assert(host.race.wideShoulder && guest.localView.wideShoulder);

  host.race.players[1].car.offRoad = true;
  exchange(3560);
  assert(guest.race.players[1].car.offRoad && guest.localView.offRoad);
  guest.localCar = CarId::Vector;
  exchange(3570);
  assert(host.race.players[1].car.carId == CarId::Rally && host.cars[1] == CarId::Rally);
  guest.localCar = CarId::Rally;

  host.write(packet);
  packet[ConsoleRoom::PAYLOAD + CarBytes + 1] = CarCount;
  BlockBattle::put32(packet + RacePacketSize - 4, BlockBattle::crc(packet, RacePacketSize - 4));
  assert(!guest.receive(hostMac, packet, sizeof(packet), 3580));

  host.write(packet);
  packet[ConsoleRoom::PAYLOAD + ShoulderByte] = 0;
  BlockBattle::put32(packet + RacePacketSize - 4, BlockBattle::crc(packet, RacePacketSize - 4));
  assert(guest.receive(hostMac, packet, sizeof(packet), 3585));
  assert(!guest.localView.legacyEdge && !guest.localView.wideShoulder);

  host.write(packet);
  packet[ConsoleRoom::PAYLOAD + CarProtocolByte] = 0;
  BlockBattle::put32(packet + RacePacketSize - 4, BlockBattle::crc(packet, RacePacketSize - 4));
  assert(guest.receive(hostMac, packet, sizeof(packet), 3590));
  assert(guest.localView.carId == CarId::Classic && guest.localView.legacyEdge);

  host.room.phase = ConsoleRoom::Finished;
  assert(host.rematch(3600));
  for (uint32_t now = 3610; now < 6600; now += 100) exchange(now, true);
  host.update(6600);
  exchange(6601, true);
  assert(host.cars[1] == CarId::Rally && guest.cars[1] == CarId::Rally);
  assert(!host.race.wideShoulder && !guest.localView.wideShoulder);
}

int main() {
  handling();
  shoulders();
  wirelessCars();
  puts("Switchback garage: four handling profiles, light and sustained dirt, line crossing from the shoulder, hard boundaries, Endless, car sync and old-host fallback passed.");
}
