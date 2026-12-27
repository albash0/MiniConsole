#include "../SwitchbackLink.h"
#include <cassert>
#include <cstdio>
#include <vector>

using namespace Switchback;

static unsigned spanAt(const Course &track, Point point) {
  RoadHit best;
  unsigned closest = 0;
  for (unsigned i = 0; i < track.roadCount; ++i) {
    const float previous = best.margin;
    consider(best,point,track.road[i],track.road[(i+1)%track.roadCount],track.half);
    if (best.margin > previous) closest = i;
  }
  return closest;
}

static Trial driveCourse(CourseId id, Layout layout, CarId vehicle, bool shortcut) {
  Trial car;
  car.reset(id,vehicle,layout);
  const Course &track = car.track();
  assert(dot(forward(car.heading),track.start.direction) > 0.999f);
  const unsigned entry = spanAt(track,track.cut[0]);
  const unsigned exit = spanAt(track,track.cut[track.cutCount-1]);
  std::vector<Point> route;
  for (unsigned i = spanAt(track,track.start.center)+1; i < track.roadCount; ++i) {
    if (shortcut && i == entry+1) {
      for (uint8_t j = 0; j < track.cutCount; ++j) route.push_back(track.cut[j]);
      i = exit+1;
    }
    if (route.empty() || length(track.road[i]-route.back()) > 2) route.push_back(track.road[i]);
  }
  route.push_back(track.road[0]);
  route.push_back(track.start.center+track.start.direction*45);

  size_t target = 0;
  bool wet = false;
  const float gateHeading = std::atan2(track.gate.direction.x,-track.gate.direction.y);
  for (int frame = 0; frame < 5000 && !car.finished; ++frame) {
    Point offset = route[target]-car.car;
    if (target+1 < route.size() && length(offset) < clamp(car.speed*0.10f+15,15,27)) {
      ++target;
      offset = route[target]-car.car;
    }
    const float targetHeading = std::atan2(offset.x,-offset.y);
    const float error = angle(targetHeading-car.heading);
    const int steer = error > 0.045f ? 1 : error < -0.045f ? -1 : 0;
    const Point gateOffset = car.car-track.gate.center;
    const float toGate = dot(gateOffset,track.gate.direction);
    const float acrossGate = std::fabs(dot(gateOffset,side(track.gate.direction)));
    const bool approaching = shortcut && car.checkpoint == 1 && !car.shortcut && toGate < 0;
    const bool boost = approaching && toGate > -38 && acrossGate < 10 &&
                       std::fabs(angle(car.heading-gateHeading)) < 0.40f;
    const Point exitDirection = target+1 < route.size() ? route[target+1]-route[target] : offset;
    const float bend = std::fabs(angle(std::atan2(exitDirection.x,-exitDirection.y)-targetHeading));
    const float slowdown = clamp((80-length(offset))/80,0,1)*clamp(bend*0.95f,0,1);
    const float top = carSpec(vehicle).topSpeed;
    float cap = top-(top-80)*slowdown;
    // Leave room to steer through the bend after the boost. At 83 the
    // replay can run onto the shoulder at the Cliff Road merge, making
    // the lap comparison depend on floating-point contraction.
    constexpr float gateApproachSpeed = 65;
    if (approaching && toGate > -145 && acrossGate < 35 && cap > gateApproachSpeed)
      cap = gateApproachSpeed;
    const bool brake = !boost && !car.boostMs &&
        (car.speed > cap+15 || (std::fabs(error) > 0.53f && car.speed > 52));
    const bool gas = boost || car.speed < 34 || (car.speed < cap && std::fabs(error) < 0.33f);
    car.step({steer,gas,boost,brake});
    wet |= wetAt(track,car.car);
  }
  assert(car.finished && car.checkpoint == 3 && car.shortcut == shortcut);
  if (id == CourseId::Floodway && shortcut) assert(wet);
  return car;
}

void checkRoom(CourseId id) {
  RaceSession host, guest;
  const uint8_t hostMac[6]{2,0,0,0,0,1}, guestMac[6]{2,0,0,0,0,2};
  uint8_t packet[RacePacketSize];
  host.open(true, 100, "Host", 500, id);
  guest.open(false, 200, "Guest", 500);
  auto exchange = [&](uint32_t now) {
    host.write(packet);
    assert(guest.receive(hostMac, packet, sizeof(packet), now));
    guest.write(packet);
    assert(host.receive(guestMac, packet, sizeof(packet), now));
  };

  host.write(packet);
  assert(!memcmp(packet, id == CourseId::RailYard ? RailSignature : CourseSignature, 4));
  ConsoleRoom::Room oldGuest;
  oldGuest.open(false, 700, "Old", 505, RailSignature);
  assert(oldGuest.receive(hostMac, packet, sizeof(packet), 506) == (id == CourseId::RailYard));
  assert(guest.receive(hostMac, packet, sizeof(packet), 507) && guest.courseId == id);
  exchange(510);
  exchange(520);
  guest.room.action(530);
  exchange(540);
  assert(host.room.canStart());
  host.room.action(550);
  exchange(3400);
  host.update(3550);
  exchange(3551);
  assert(guest.room.phase == ConsoleRoom::Playing && guest.haveSnapshot);
  assert(guest.localView.courseId == id && guest.race.courseId == id);
  assert(&guest.localView.track() == &course(id,Layout::Race));
  assert(std::fabs(host.race.players[1].car.car.x - guest.localView.car.x) <= 0.07f);

  host.write(packet);
  packet[ConsoleRoom::PAYLOAD + CourseByte] = 255;
  BlockBattle::put32(packet + RacePacketSize - 4, BlockBattle::crc(packet, RacePacketSize - 4));
  assert(!guest.receive(hostMac, packet, sizeof(packet), 3552) && guest.courseId == id);

  host.room.phase = ConsoleRoom::Finished;
  assert(host.rematch(3600) && host.courseId == id);
  exchange(3610);
  assert(guest.room.phase == ConsoleRoom::Countdown && guest.courseId == id);
}

int main() {
  for (CourseId id : {CourseId::CliffRoad, CourseId::Floodway}) {
    const Course &solo = course(id,Layout::TimeTrial);
    assert(solo.road != course(id,Layout::Race).road);
    assert(roadAt(solo.gate.center,false,solo).margin < 0);
    assert(roadAt(solo.gate.center,true,solo).margin > 0);
    for (CarId car : {CarId::Classic, CarId::Vector, CarId::Rocket, CarId::Rally}) {
      const Trial main = driveCourse(id,Layout::TimeTrial,car,false);
      const Trial cut = driveCourse(id,Layout::TimeTrial,car,true);
      assert(cut.elapsed < main.elapsed);
      std::printf("%s %s main %lu ms / shortcut %lu ms\n", terrainName(solo.terrain), carSpec(car).name,
                  (unsigned long)main.elapsed, (unsigned long)cut.elapsed);
    }
    const Trial main = driveCourse(id,Layout::Race,CarId::Classic,false);
    const Trial cut = driveCourse(id,Layout::Race,CarId::Classic,true);
    std::fprintf(stderr, "%s race main %lu ms / shortcut %lu ms\n", terrainName(solo.terrain),
                 (unsigned long)main.elapsed, (unsigned long)cut.elapsed);
    assert(cut.elapsed < main.elapsed);
  }
  for (CourseId id : {CourseId::RailYard, CourseId::CliffRoad, CourseId::Floodway}) checkRoom(id);
  Trial dry, wet;
  dry.speed = wet.speed = TopSpeed;
  for (int i = 0; i < 12; ++i) {
    dry.drive({1, true}, 16);
    wet.drive({1, true}, 16, 0.56f);
  }
  assert(dry.travel > wet.travel && dry.heading == wet.heading);
  puts("Switchback courses: new solo maps and original wireless routes, oriented gates, every car, wet grip, map sync and rematch passed.");
}
