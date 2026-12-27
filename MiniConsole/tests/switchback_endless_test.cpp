#include "../SwitchbackEndless.h"
#include <cassert>
#include <cstdio>

using namespace Switchback;

static void checkTerrainProfiles() {
  constexpr int Zones = uint8_t(Terrain::Count), Samples = 20;
  float slopes[Zones][Samples];
  for (int zone = 0; zone < Zones; ++zone) {
    EndlessRun run;
    run.reset(4839);
    run.origin = (2 * Zones + zone) * EndlessRun::ZoneLength;
    run.car.started = true;
    for (int sample = 0; sample < Samples; ++sample) {
      // Scroll by one segment to compare generated geometry at the same
      // difficulty with the same seed, independent of the driver's inputs.
      run.car.car = run.centerAt(-2 * float(EndlessRun::Segment) - 1);
      run.step({}, 0);
      const auto *tail = run.road + EndlessRun::PointCount - 2;
      slopes[zone][sample] = tail[1].x - tail[0].x;
    }
  }
  for (int i = 0; i < Zones; ++i) {
    for (int j = i+1; j < Zones; ++j) {
      float difference = 0;
      for (int sample = 0; sample < Samples; ++sample)
        difference += std::fabs(slopes[i][sample]-slopes[j][sample]);
      assert(difference > 30);
    }
  }
}

static void drive(EndlessRun &run, uint32_t checkpoints, bool geometryStress = false) {
  uint32_t lastGate = 0;
  for (uint32_t frame = 0; frame < 120000 && !run.car.finished && run.checkpoints < checkpoints; ++frame) {
    if (geometryStress) run.remaining = EndlessRun::ClockCap;
    const Point next = run.centerAt(run.car.car.y - (28 + run.car.speed * 0.12f));
    const Point offset = next - run.car.car;
    const float error = angle(std::atan2(offset.x, -offset.y) - run.car.heading);
    const int steer = error > 0.045f ? 1 : error < -0.045f ? -1 : 0;
    const bool gas = std::fabs(error) < 0.32f || run.car.speed < 70;
    const uint32_t before = run.distance;
    const uint32_t gate = uint32_t(float(run.origin) - run.gateY);
    const float lookY = run.car.car.y - 85;
    const Point boostPoint = run.centerAt(lookY) - next;
    const float aheadError = angle(std::atan2(boostPoint.x,-boostPoint.y)-run.car.heading);
    const bool boost = run.car.speed > 65 && std::fabs(error) < 0.09f && std::fabs(aheadError) < 0.22f;
    run.step({steer, gas, boost, false}, 16);
    assert(run.distance >= before && run.remaining <= EndlessRun::ClockCap);
    assert(run.car.car.y >= -2 * float(EndlessRun::Segment) - 0.001f);
    if (run.gatePassed) {
      const uint32_t spacing = EndlessRun::FirstGate + (run.checkpoints-1) * EndlessRun::GateStep;
      assert(gate-lastGate == (spacing < EndlessRun::MaxGate ? spacing : EndlessRun::MaxGate));
      assert(run.car.charges >= 1 && run.lastBonus <= 5578);
      lastGate = gate;
    }
  }
}

int main() {
  EndlessRun run, same, different;
  run.reset(4839);
  same.reset(4839);
  different.reset(2745);
  bool differs = false;
  for (int i = 0; i < EndlessRun::PointCount; ++i) {
    assert(run.road[i].x == same.road[i].x && run.road[i].y == same.road[i].y);
    differs |= run.road[i].x != different.road[i].x;
  }
  assert(differs);
  for (int i = 0; i < 40; ++i) run.step({}, 16);
  assert(!run.car.started && run.remaining == EndlessRun::ClockCap);
  run.step({0, true}, 16);
  assert(run.car.started && run.remaining == EndlessRun::ClockCap - 16);
  for (int i = 0; i < 700 && !run.car.finished; ++i) run.step({}, 16);
  assert(run.car.finished && !run.remaining && run.checkpoints == 0);
  const uint32_t idleDistance = run.distance;
  run.step({1, true, true}, 16);
  assert(run.distance == idleDistance);

  constexpr uint32_t seeds[] = {1, 42, 4839, 0x9c7df25a};
  uint8_t environments = 0;
  for (uint32_t m = 0; m < 5 * EndlessRun::ZoneLength; m += EndlessRun::ZoneLength) {
    environments |= 1U << uint8_t(same.terrainAt(-float(m)));
  }
  assert(environments == (1U << uint8_t(Terrain::Count)) - 1);
  same.origin = 3 * EndlessRun::ZoneLength + 64;
  bool wetLane = false;
  for (int i = 1; i + 1 < EndlessRun::PointCount; ++i) {
    Puddle pool;
    if (!same.puddleAt(i, pool)) continue;
    wetLane |= same.wet(pool.center);
  }
  assert(wetLane);
  checkTerrainProfiles();
  for (uint32_t seed : seeds) {
    run.reset(seed);
    drive(run, 16);
    assert(run.checkpoints == 16 && run.metres() >= 1150);
    run.reset(seed);
    drive(run, 120, true);
    assert(!run.car.finished && run.checkpoints == 120);
    assert(run.metres() >= 10200 && run.origin > 101000);
    assert(run.car.charges > 0);
    for (int i = 1; i < EndlessRun::PointCount; ++i) {
      assert(run.road[i - 1].y - run.road[i].y == EndlessRun::Segment);
      assert(std::fabs(run.road[i].x - run.road[i - 1].x) <= 46.01f);
    }
  }
  std::puts("Switchback Endless: varied seeded routes, progressive gate gaps, five environments, wet lanes, bounded rolling roads, 16 timed gates and 120 simulated checkpoint scrolls on four seeds passed.");
}
