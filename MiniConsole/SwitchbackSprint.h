#pragma once

#include <cmath>
#include <cstdint>

namespace Switchback {
struct Point {
  float x, y;
  Point operator+(Point other) const { return {x + other.x, y + other.y}; }
  Point operator-(Point other) const { return {x - other.x, y - other.y}; }
  Point operator*(float scale) const { return {x * scale, y * scale}; }
};

inline float dot(Point a, Point b) { return a.x * b.x + a.y * b.y; }
inline float length(Point v) { return std::sqrt(dot(v, v)); }
inline Point unit(Point v) { return v * (1.0f / length(v)); }
inline Point side(Point v) { return {-v.y, v.x}; }
inline Point forward(float heading) { return {std::sin(heading), -std::cos(heading)}; }
inline float clamp(float v, float low, float high) { return v < low ? low : v > high ? high : v; }
inline float angle(float radians) {
  constexpr float Pi = 3.14159265f;
  if (radians > Pi) return radians - 2 * Pi;
  if (radians < -Pi) return radians + 2 * Pi;
  return radians;
}

constexpr Point Main[] = {{140,660}, {140,370}, {140,200}, {165,105}, {245,55},
  {470,55}, {560,100}, {590,185}, {590,330}, {557,420}, {464,475}, {415,535},
  {446,595}, {520,616}, {556,678}, {530,750}, {453,789}, {285,789}, {178,750}};
constexpr Point Shortcut[] = {{140,252}, {149,219}, {170,191}, {210,173}, {260,166}, {438,166}, {530,180}, {590,220}};
constexpr Point Start = {140,540};
constexpr Point Gate = {234,170};
constexpr float RoadHalf = 24, CutHalf = 14;
constexpr int MainCount = sizeof(Main) / sizeof(*Main);
constexpr int CutCount = sizeof(Shortcut) / sizeof(*Shortcut);

struct Line {
  Point center, direction;
  float half;
  bool crossed(Point from, Point to) const {
    const float a = dot(from - center, direction), b = dot(to - center, direction);
    if (a >= 0 || b < 0 || a == b) return false;
    Point crossing = from + (to - from) * (-a / (b - a));
    return std::fabs(dot(crossing - center, side(direction))) <= half;
  }
};

constexpr Line StartLine{Start, {0,-1}, RoadHalf};
constexpr Line Checks[] = {{{140,247}, {0,-1}, RoadHalf},
                            {{590,295}, {0,1}, RoadHalf},
                            {{341,789}, {-1,0}, RoadHalf}};
constexpr Line BoostGate{Gate, {1,0}, CutHalf};

struct RoadHit {
  Point center{};
  float distanceSq = 1e9f;
  float limit = 0;
  float margin = -1e9f;
};

inline void consider(RoadHit &best, Point p, Point a, Point b, float width) {
  Point direction = b - a;
  float t = clamp(dot(p - a, direction) / dot(direction, direction), 0, 1);
  Point closest = a + direction * t;
  Point delta = p - closest;
  float distanceSq = dot(delta, delta);
  // Compare edges as well as centerlines so the wide road wins at a merge.
  float margin = width - std::sqrt(distanceSq);
  if (margin > best.margin) best = {closest, distanceSq, width, margin};
}

inline RoadHit roadAt(Point p, bool gateOpen) {
  RoadHit hit;
  for (int i = 0; i < MainCount; ++i)
    consider(hit, p, Main[i], Main[(i + 1) % MainCount], RoadHalf - 3);
  for (int i = 0; i + 1 < CutCount; ++i) {
    const Point a = Shortcut[i], b = Shortcut[i + 1];
    if (!gateOpen && i < CutCount - 2 && b.x > Gate.x - CutHalf) {
      if (a.x >= Gate.x - CutHalf) continue;
      const float t = (Gate.x - CutHalf - a.x) / (b.x - a.x);
      consider(hit, p, a, a + (b-a)*t, CutHalf - 3);
    } else consider(hit, p, a, b, CutHalf - 3);
  }
  return hit;
}

struct Input {
  int steer = 0;
  bool gas = false, boost = false;
};

struct Trial {
  Point car = Start + Point{0, 5};
  float heading = 0, camera = 0, speed = 0;
  uint32_t elapsed = 0, boostMs = 0, bumpMs = 0;
  uint8_t checkpoint = 0, charges = 1, laps = 0, goal = 1;
  bool started = false, finished = false, shortcut = false, rewarded = false;

  void step(Input input, uint32_t ms = 16) {
    if (finished) return;
    if (input.boost && charges && !boostMs) {
      --charges;
      boostMs = 1250;
    }
    const float dt = ms * 0.001f;
    const float topSpeed = boostMs ? 146 : 88;
    if (input.gas || boostMs) speed += (boostMs ? 156 : 86) * dt;
    else speed -= (27 + speed * 0.38f) * dt;
    speed = clamp(speed, 0, topSpeed);
    if (speed > 1) {
      const float grip = clamp(speed / 35, 0.28f, 1.0f);
      heading = angle(heading + input.steer * (input.gas ? 1.95f : 2.60f) * grip * dt);
    }
    camera = angle(camera + angle(heading - camera) * clamp(dt * 12, 0, 1));

    Point from = car;
    Point next = car + forward(heading) * (speed * dt);
    // A charge opens the entry for this pass, even when the boost ends inside.
    if (!shortcut && checkpoint == 1 && boostMs && BoostGate.crossed(from, next))
      shortcut = true;
    RoadHit road = roadAt(next, shortcut || (checkpoint == 1 && boostMs));
    if (road.margin < 0) {
      Point offset = next - road.center;
      next = road.center + offset * (road.limit / std::sqrt(road.distanceSq));
      speed *= bumpMs ? 0.96f : 0.64f;
      bumpMs = 150;
    }
    if (started) elapsed += ms;
    car = next;
    if (!started && StartLine.crossed(from, car)) started = true;
    if (started && checkpoint < 3 && Checks[checkpoint].crossed(from, car)) ++checkpoint;
    if (started && checkpoint == 3 && StartLine.crossed(from, car)) {
      finished = ++laps >= goal;
      if (!finished) {
        checkpoint = 0;
        shortcut = rewarded = false;
      }
    }

    // Outside wall contact cancels the apex bonus for this pass.
    const Point apex = car - Point{421, 537};
    if (!rewarded && checkpoint == 2 && dot(apex, apex) < 25 * 25 && !bumpMs && speed > 40) {
      rewarded = true;
      if (charges < 3) ++charges;
    }
    boostMs = boostMs > ms ? boostMs - ms : 0;
    bumpMs = bumpMs > ms ? bumpMs - ms : 0;
  }
};
} // namespace Switchback
