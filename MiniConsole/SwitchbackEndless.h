#pragma once
#include "SwitchbackSprint.h"

namespace Switchback {
struct EndlessRun {
  static constexpr int PointCount = 16;
  static constexpr uint32_t Segment = 48;
  static constexpr float Width = 20;
  static constexpr uint32_t FirstGate = 640, GateStep = 16, MaxGate = 864;
  static constexpr uint32_t ZoneLength = 2160;
  static constexpr uint32_t ClockCap = 8100;

  Trial car;
  Point road[PointCount]{};
  float gateY = -float(FirstGate);
  uint32_t remaining = ClockCap, checkpoints = 0, distance = 0, lastBonus = 0;
  uint32_t origin = 0;
  bool gatePassed = false;

  void reset(uint32_t seed, CarId vehicle = CarId::Classic) {
    *this = EndlessRun{};
    rng = seed ? seed : 1;
    car.car = {0, 0};
    car.carId = vehicle;
    for (int i = 0; i < 5; ++i) road[i] = {0, (2 - i) * float(Segment)};
    for (int i = 5; i < PointCount; ++i) road[i] = nextPoint(road[i - 1]);
  }

  Point centerAt(float y, float *slope = nullptr) const {
    const float i = clamp((road[0].y - y) / Segment, 0, PointCount - 1);
    const int segment = int(i) < PointCount - 1 ? int(i) : PointCount - 2;
    const Point span = road[segment + 1] - road[segment];
    if (slope) *slope = span.x / Segment;
    return road[segment] + span * (i - segment);
  }

  Line checkpointLine() const {
    float slope;
    const Point center = centerAt(gateY, &slope);
    return {center, {0, -1}, Width * std::sqrt(1 + slope * slope)};
  }

  Terrain terrainAt(float y) const {
    constexpr Terrain Tour[] = {Terrain::Rail, Terrain::Pine, Terrain::Cliff, Terrain::Flood, Terrain::Salt};
    return Tour[(worldAt(y) / ZoneLength) % uint8_t(Terrain::Count)];
  }

  Terrain terrain() const { return terrainAt(car.car.y); }

  bool puddleAt(int index, Puddle &out) const {
    const uint32_t segment = origin / Segment + index;
    if (segment % 3 != 1 || terrainAt(road[index].y) != Terrain::Flood) return false;
    const float y = road[index].y + 14;
    out = {centerAt(y) + Point{segment % 2 ? 11.0f : -11.0f, 0}, {11, 19}};
    return true;
  }

  bool wet(Point point) const {
    for (int i = 1; i + 1 < PointCount; ++i) {
      Puddle puddle;
      if (std::fabs(point.y - road[i].y) < 35 && puddleAt(i, puddle) && puddle.covers(point)) return true;
    }
    return false;
  }

  uint32_t metres() const { return distance / 10; }

  void step(Input input, uint32_t ms) {
    gatePassed = false;
    if (car.finished) return;
    car.started |= input.gas || input.boost;
    const uint32_t tick = car.started && ms > remaining ? remaining : ms;
    Point next = car.drive(input, tick, wet(car.car) ? 0.64f : 1.0f);
    RoadHit hit;
    for (int i = 1; i < PointCount; ++i) consider(hit, next, road[i - 1], road[i], Width - 3);
    car.car = car.stayOnRoad(next, hit, tick, 13);
    car.tickTimers(tick);
    if (!car.started) return;

    car.elapsed += tick;
    remaining -= tick;
    if (car.car.y <= gateY) {
      gatePassed = true;
      if (checkpoints < UINT32_MAX) ++checkpoints;
      constexpr uint32_t MaxRamp = (MaxGate - FirstGate) / GateStep;
      const uint32_t difficulty = checkpoints < MaxRamp ? checkpoints : MaxRamp;
      // Longer gaps earn slightly more time, but still demand more pace.
      const uint32_t bonus = 4850 + 52 * difficulty;
      lastBonus = bonus < ClockCap - remaining ? bonus : ClockCap - remaining;
      remaining += lastBonus;
      if (car.charges < 3) ++car.charges;
      gateY -= FirstGate + GateStep * difficulty;
    }

    const uint32_t local = car.car.y < 0 ? uint32_t(-car.car.y) : 0;
    const uint32_t score = local > UINT32_MAX - origin ? UINT32_MAX : origin + local;
    if (score > distance) distance = score;
    car.finished = !remaining;

    // Keep geometry and the camera in local coordinates for arbitrarily long runs.
    while (car.car.y < -2 * float(Segment)) {
      for (int i = 0; i < PointCount - 1; ++i)
        road[i] = road[i + 1] + Point{0, float(Segment)};
      origin = origin > UINT32_MAX - Segment ? UINT32_MAX : origin + Segment;
      road[PointCount - 1] = nextPoint(road[PointCount - 2]);
      car.car.y += Segment;
      gateY += Segment;
    }
  }

private:
  uint32_t rng = 1;
  int bendFor = 0, direction = 0;
  Terrain lastTerrain = Terrain::Rail;
  float target = 0, lateralStep = 0;

  uint32_t worldAt(float y) const {
    const int64_t world = int64_t(origin) - int64_t(std::floor(y));
    return world < 0 ? 0 : world > UINT32_MAX ? UINT32_MAX : uint32_t(world);
  }

  uint32_t random() {
    rng ^= rng << 13;
    rng ^= rng >> 17;
    rng ^= rng << 5;
    return rng;
  }

  Point nextPoint(Point last) {
    struct Bends { uint8_t lateral, response, minimum, variation; };
    constexpr Bends Profiles[] = {
      {34, 21, 2, 3}, // Rail Yard: linked switchbacks
      {39, 24, 2, 3}, // Cliff Road: steeper, sustained bends
      {35, 19, 2, 4}, // Floodway: uneven meanders around wet lanes
      {34, 28, 2, 2}, // Pine Pass: quick changes of direction
      {31, 13, 3, 4}, // Salt Flats: broad curves linked by straightaways
    };
    const float y = last.y - Segment;
    const Terrain terrain = terrainAt(y);
    const Bends &profile = Profiles[uint8_t(terrain)];
    const uint32_t stage = worldAt(y) / 900;
    const float ramp = stage < 7 ? stage : 7;
    const bool newTerrain = terrain != lastTerrain;
    const bool nearEdge = target * (last.x + lateralStep) > 0 &&
                          std::fabs(last.x + lateralStep) > 112;
    if (!bendFor || newTerrain || nearEdge) {
      if (terrain == Terrain::Salt && (newTerrain || (target != 0 && !nearEdge))) {
        target = 0;
        bendFor = 3 + random() % 4;
      } else {
        direction = direction ? -direction : (random() % 2 ? 1 : -1);
        if (std::fabs(last.x) > 90) direction = last.x > 0 ? -1 : 1;
        target = direction * (profile.lateral + ramp - random() % 7);
        bendFor = profile.minimum + random() % profile.variation;
      }
    }
    lastTerrain = terrain;
    --bendFor;
    const float response = profile.response + ramp * 0.2f;
    lateralStep += clamp(target - lateralStep, -response, response);
    return {last.x + lateralStep, y};
  }
};
}
