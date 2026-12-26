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
  bool crossed(Point from, Point to, float extra = 0) const {
    const float a = dot(from - center, direction), b = dot(to - center, direction);
    if (a >= 0 || b < 0 || a == b) return false;
    Point crossing = from + (to - from) * (-a / (b - a));
    return std::fabs(dot(crossing - center, side(direction))) <= half + extra;
  }
};

constexpr Line StartLine{Start, {0,-1}, RoadHalf};
constexpr Line Checks[] = {{{140,247}, {0,-1}, RoadHalf},
                            {{590,295}, {0,1}, RoadHalf},
                            {{341,789}, {-1,0}, RoadHalf}};
constexpr Line BoostGate{Gate, {1,0}, CutHalf};

enum class Terrain : uint8_t { Rail, Cliff, Flood, Pine, Salt, Count };
enum class CourseId : uint8_t { RailYard, CliffRoad, Floodway, Count };
enum class Layout : uint8_t { Race, TimeTrial };

inline const char *terrainName(Terrain terrain) {
  constexpr const char *Names[] = {"RAIL YARD", "CLIFF ROAD", "FLOODWAY", "PINE PASS", "SALT FLATS"};
  return Names[uint8_t(terrain)];
}

struct Puddle {
  Point center, radius;
  bool covers(Point point) const {
    const Point delta = point - center;
    const Point scaled{delta.x / radius.x, delta.y / radius.y};
    return dot(scaled, scaled) <= 1;
  }
};

struct Course {
  const Point *road, *cut;
  uint8_t roadCount, cutCount;
  float half, cutHalf;
  Line start, checks[3], gate;
  Point apex;
  Terrain terrain;
  const Puddle *water = nullptr;
  uint8_t waterCount = 0;
};

// The wireless race layouts retain their original geometry for mixed firmware rooms.
constexpr Point CliffLoop[] = {
  {115,687},{115,420},{115,223},{155,120},{241,77},{368,77},{468,116},
  {521,195},{516,274},{471,327},{487,382},{584,425},{625,499},
  {611,580},{516,617},{412,610},{357,641},{379,697},{485,730},
  {508,779},{446,829},{240,823},{148,782}
};
constexpr Point CliffCut[] = {
  {115,239},{136,207},{174,184},{224,175},{309,173},{412,186},{478,228},{516,274}
};
constexpr Point FloodLoop[] = {
  {122,668},{122,386},{122,204},{157,127},{226,76},{298,70},{362,119},{424,113},
  {491,66},{562,78},{610,143},{624,217},{597,329},{546,399},{453,445},{427,502},
  {473,557},{565,572},{621,642},{602,730},{531,780},{414,804},{238,782},{150,737}
};
constexpr Point FloodCut[] = {
  {122,270},{137,238},{167,212},{212,193},{270,184},{377,183},{481,192},
  {548,215},{580,246},{594,284},{598,314}
};
constexpr Puddle FloodWater[] = {
  {{349,187},{49,12}},{{460,190},{35,12}},{{548,218},{22,11}},{{548,385},{18,23}},
  {{465,552},{23,13}},{{601,682},{14,33}},{{356,794},{32,11}},{{131,334},{9,33}}
};

constexpr Course Courses[] = {
  {Main, Shortcut, MainCount, CutCount, RoadHalf, CutHalf, StartLine,
   {Checks[0], Checks[1], Checks[2]}, BoostGate, {421,537}, Terrain::Rail},
  {CliffLoop, CliffCut, sizeof(CliffLoop)/sizeof(*CliffLoop), sizeof(CliffCut)/sizeof(*CliffCut),
   24, 15, {{115,557},{0,-1},24}, {{{115,258},{0,-1},24},{{599,452},{0.48f,0.88f},27},
   {{334,826},{-1,0},25}}, {{243,175},{1,0},15}, {361,652}, Terrain::Cliff},
  {FloodLoop, FloodCut, sizeof(FloodLoop)/sizeof(*FloodLoop), sizeof(FloodCut)/sizeof(*FloodCut),
   25, 16, {{122,552},{0,-1},25}, {{{122,285},{0,-1},25},{{598,312},{0,1},26},
   {{330,794},{-1,0},26}}, {{274,184},{1,0},16}, {432,506}, Terrain::Flood,
   FloodWater, sizeof(FloodWater)/sizeof(*FloodWater)}
};

// Cliff Road climbs the east face first, then descends through the west
// hairpins. The narrow ridge cut bypasses the uphill switchback.
constexpr Point CliffTrialLoop[] = {
  {550,744},{638,640},{646,527},{604,456},{510,417},{474,359},{479,302},
  {541,259},{610,227},{628,165},{575,93},{485,65},{384,83},{318,142},
  {282,217},{193,265},{121,245},{74,288},{75,354},{132,412},{233,452},
  {281,505},{276,570},{205,630},{184,696},{226,758},{329,794},{454,790}
};
constexpr Point CliffTrialCut[] = {
  {633,505},{647,474},{665,430},{670,366},{669,294},{659,223},{633,170},{597,123}
};

// Floodway starts westbound, then takes a wide loop around the north marsh.
// The direct causeway trades most of that distance for narrow, wet pavement.
constexpr Point FloodTrialLoop[] = {
  {495,691},{370,704},{249,736},{145,711},{81,638},{77,527},{122,442},
  {205,385},{300,356},{356,305},{366,227},{331,158},{347,99},{420,61},
  {516,69},{600,121},{640,205},{631,289},{593,363},{545,379},{513,425},
  {542,482},{603,510},{650,562},{640,625},{579,674}
};
constexpr Point FloodTrialCut[] = {
  {264,367},{304,374},{356,385},{416,391},{475,388},{526,386},{560,374}
};
constexpr Puddle FloodTrialWater[] = {
  {{147,426},{13,24}},{{299,354},{24,13}},{{337,179},{14,24}},
  {{625,215},{15,23}},{{522,425},{14,22}},{{608,519},{16,22}},
  {{315,717},{22,12}},{{376,387},{24,11}},{{440,390},{28,15}},{{503,386},{18,11}}
};
constexpr Course TimeTrialCourses[] = {
  Courses[uint8_t(CourseId::RailYard)],
  {CliffTrialLoop, CliffTrialCut, sizeof(CliffTrialLoop)/sizeof(*CliffTrialLoop),
   sizeof(CliffTrialCut)/sizeof(*CliffTrialCut), 20, 13,
   {{594,692},{0.646f,-0.763f},20},
   {{{644,553},{0.071f,-0.998f},20},{{74.5f,321},{0.015f,1},20},{{391.5f,792},{0.999f,-0.032f},20}},
   {{667.5f,398},{0.078f,-0.997f},13}, {241,600}, Terrain::Cliff},
  {FloodTrialLoop, FloodTrialCut, sizeof(FloodTrialLoop)/sizeof(*FloodTrialLoop),
   sizeof(FloodTrialCut)/sizeof(*FloodTrialCut), 28, 15,
   {{432.5f,697.5f},{-0.995f,0.103f},28},
   {{{237,375},{0.956f,-0.292f},28},{{529,402},{-0.571f,0.821f},28},{{645,593.5f},{-0.157f,0.988f},28}},
   {{386,388},{0.995f,0.100f},15}, {626,536}, Terrain::Flood,
   FloodTrialWater, sizeof(FloodTrialWater)/sizeof(*FloodTrialWater)}
};
constexpr uint8_t CourseCount = sizeof(Courses)/sizeof(*Courses);
static_assert(CourseCount == uint8_t(CourseId::Count), "Each track ID needs a course");
static_assert(CourseCount == sizeof(TimeTrialCourses)/sizeof(*TimeTrialCourses),
              "Each track ID needs a time trial");
constexpr uint8_t maxCoursePoints() {
  uint8_t longest = 0;
  for (uint8_t i = 0; i < CourseCount; ++i) {
    if (Courses[i].roadCount > longest) longest = Courses[i].roadCount;
    if (TimeTrialCourses[i].roadCount > longest) longest = TimeTrialCourses[i].roadCount;
  }
  return longest;
}
inline const Course &course(CourseId id, Layout layout = Layout::Race) {
  return (layout == Layout::TimeTrial ? TimeTrialCourses : Courses)[uint8_t(id)];
}

inline bool wetAt(const Course &track, Point position) {
  for (uint8_t i = 0; i < track.waterCount; ++i)
    if (track.water[i].covers(position)) return true;
  return false;
}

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

inline RoadHit roadAt(Point p, bool gateOpen, const Course &track = Courses[0]) {
  RoadHit hit;
  for (int i = 0; i < track.roadCount; ++i)
    consider(hit, p, track.road[i], track.road[(i + 1) % track.roadCount], track.half - 3);
  // Measure along the gate's own heading so the locked entry works for
  // both the original east-facing cuts and the northbound ridge.
  for (int i = 0; i + 1 < track.cutCount; ++i) {
    const Point a = track.cut[i], b = track.cut[i + 1];
    if (!gateOpen && i < track.cutCount - 2) {
      const float end = dot(b - track.gate.center, track.gate.direction) + track.cutHalf;
      if (end > 0) {
        const float begin = dot(a - track.gate.center, track.gate.direction) + track.cutHalf;
        if (begin >= 0) continue;
        consider(hit, p, a, a + (b-a) * (begin / (begin-end)), track.cutHalf - 3);
        continue;
      }
    }
    consider(hit, p, a, b, track.cutHalf - 3);
  }
  return hit;
}

constexpr float TopSpeed = 178, BoostTopSpeed = 242;
constexpr float Shoulder = 8, DirtShoulder = 19;

enum class CarId : uint8_t { Classic, Vector, Rocket, Rally, Count };

struct CarSpec {
  const char *name, *description;
  float topSpeed, boostSpeed, acceleration, turn, grip, dirtDrag;
  float width, length;
  uint16_t paint;
};

constexpr CarSpec Cars[] = {
  {"Classic", "Balanced handling", TopSpeed, BoostTopSpeed, 158, 1.00f, 1.00f, 1.00f, 1.00f, 1.00f, 0x5F5D},
  {"Vector", "Quick through corners", 164, 225, 168, 1.20f, 1.22f, 1.08f, 0.86f, 0.93f, 0xFB08},
  {"Rocket", "Fast on straights", 202, 242, 143, 0.86f, 0.80f, 1.10f, 0.95f, 1.16f, 0xC3BE},
  {"Rally", "Carries speed on dirt", 172, 232, 180, 1.02f, 0.96f, 0.72f, 1.14f, 0.94f, 0xFDC7},
};
constexpr uint8_t CarCount = sizeof(Cars) / sizeof(*Cars);
static_assert(CarCount == uint8_t(CarId::Count), "Each car ID needs a profile");
constexpr const CarSpec &carSpec(CarId id) { return Cars[uint8_t(id)]; }

struct Input {
  int steer = 0;
  bool gas = false, boost = false, handbrake = false;
};

struct Trial {
  Point car = Start + Point{0, 5};
  CourseId courseId = CourseId::RailYard;
  CarId carId = CarId::Classic;
  Layout layout = Layout::Race;
  float heading = 0, camera = 0, speed = 0, travel = 0;
  uint32_t elapsed = 0, boostMs = 0, bumpMs = 0;
  uint8_t checkpoint = 0, charges = 1, laps = 0, goal = 1;
  bool started = false, finished = false, shortcut = false, rewarded = false, drifting = false;
  bool offRoad = false, legacyEdge = false, wideShoulder = true;

  const Course &track() const { return course(courseId, layout); }

  void reset(CourseId id, CarId vehicle = CarId::Classic, Layout mode = Layout::Race) {
    *this = Trial{};
    courseId = id;
    carId = vehicle;
    layout = mode;
    const Line &line = track().start;
    car = line.center - line.direction * 5;
    heading = travel = camera = std::atan2(line.direction.x, -line.direction.y);
  }

  Point drive(Input input, uint32_t ms, float tractionScale = 1.0f) {
    if (input.boost && charges && !boostMs) {
      --charges;
      boostMs = 1250;
    }
    const float dt = ms * 0.001f;
    const CarSpec &spec = carSpec(carId);
    constexpr float MinDriftSpeed = 27;
    tractionScale *= spec.grip;
    if (input.handbrake) {
      // Keep the straight-line brake strong and carry speed while sliding.
      const bool driftBraking = speed > MinDriftSpeed && (input.steer != 0 || drifting);
      const float driftDrag = input.gas ? 14 + speed * 0.16f : 34 + speed * 0.28f;
      speed -= (driftBraking ? driftDrag : 57 + speed * 0.48f) * dt;
    } else if (boostMs) speed += 225 * dt;
    else if (!input.gas) speed -= (48 + speed * 0.58f) * dt;
    else if (speed > spec.topSpeed) speed = clamp(speed - 155 * dt, spec.topSpeed, spec.boostSpeed);
    else speed = clamp(speed + spec.acceleration * dt, 0, spec.topSpeed);
    // Carry the excess speed out of a boost, then bleed back to normal pace.
    speed = clamp(speed, 0, spec.boostSpeed);

    if (speed > 1) {
      const float grip = clamp(speed / 36, 0.32f, 1.0f);
      const float turnRate = input.handbrake ? 2.00f : input.gas ? 1.20f : 1.52f;
      heading = angle(heading + input.steer * turnRate * spec.turn * grip * dt);
    }
    // Limit how quickly the tires can change the direction of travel. The
    // same grip produces less correction at speed, especially with B held.
    const bool sliding = input.handbrake && speed > MinDriftSpeed;
    const float speedFraction = clamp(speed / spec.topSpeed, 0, 1);
    const float traction = (sliding ? 3.7f : 21.0f - 12.5f * speedFraction) * tractionScale;
    const float maxCorrection = (sliding ? 220.0f : 480.0f) * dt * tractionScale / (speed > 36 ? speed : 36);
    const float correction = angle(heading - travel) * clamp(dt * traction, 0, 1);
    travel = angle(travel + clamp(correction, -maxCorrection, maxCorrection));
    drifting = sliding && std::fabs(angle(heading - travel)) > 0.09f;
    const float chaseTarget = angle(travel + 0.35f * angle(heading - travel));
    camera = angle(camera + angle(chaseTarget - camera) * clamp(dt * 12, 0, 1));

    return car + forward(travel) * (speed * dt);
  }

  Point stayOnRoad(Point next, const RoadHit &road, uint32_t ms, float runoff = DirtShoulder) {
    offRoad = !legacyEdge && road.margin < 0;
    if (road.margin >= 0) return next;

    const Point offset = next - road.center;
    if (legacyEdge) {
      // Guests in older rooms predict the same edge response as their host.
      speed *= bumpMs ? 0.96f : 0.64f;
      bumpMs = 150;
      return road.center + offset * (road.limit / std::sqrt(road.distanceSq));
    }

    const auto &spec = carSpec(carId);
    float drag;
    if (wideShoulder) {
      const float depth = clamp(-road.margin / 10.0f, 0, 1);
      const float dirtPace = spec.topSpeed * (0.94f - 0.60f * depth * spec.dirtDrag);
      const float excess = clamp(speed - dirtPace, 0, spec.boostSpeed);
      // Drag rises above dirt pace. At low speed throttle still has enough
      // power to pull away and steer back onto the asphalt.
      drag = (15 + 65 * depth + 3.2f * excess) * spec.dirtDrag;
    } else {
      const float depth = clamp(-road.margin / 4.0f, 0, 1);
      drag = (15 + 0.17f * speed + depth * (160 + 0.55f * speed)) * spec.dirtDrag;
    }
    speed = clamp(speed - drag * ms * 0.001f, 0, speed);
    const float limit = road.limit + runoff;
    if (road.distanceSq <= limit * limit) return next;

    // A direct hit on the outer barrier still has an impact. A shallow
    // brush across the shoulder never takes the wall penalty.
    if (!bumpMs) {
      const float incidence = clamp(dot(forward(travel), offset) / std::sqrt(road.distanceSq), 0, 1);
      speed *= 1 - 0.18f * incidence * spec.dirtDrag;
    }
    bumpMs = 150;
    return road.center + offset * (limit / std::sqrt(road.distanceSq));
  }

  void tickTimers(uint32_t ms) {
    boostMs = boostMs > ms ? boostMs - ms : 0;
    bumpMs = bumpMs > ms ? bumpMs - ms : 0;
  }

  void step(Input input, uint32_t ms = 16) {
    if (finished) return;
    const Course &track = this->track();
    const Point from = car;
    Point next = drive(input, ms, wetAt(track, from) ? 0.56f : 1.0f);
    // A charge opens the entry for this pass, even when the boost ends inside.
    if (!shortcut && checkpoint == 1 && boostMs && track.gate.crossed(from, next))
      shortcut = true;
    const bool gateOpen = shortcut || (checkpoint == 1 && boostMs);
    const RoadHit road = roadAt(next, gateOpen, track);
    const bool atLockedGate = !gateOpen && road.limit == track.cutHalf - 3 &&
                              dot(next - track.gate.center, track.gate.direction) >= -5;
    const float runoff = legacyEdge ? 0 : wideShoulder ? DirtShoulder : Shoulder;
    next = stayOnRoad(next, road, ms, atLockedGate ? 0 : runoff);
    if (started) elapsed += ms;
    car = next;
    const float lineExtra = runoff;
    if (!started && track.start.crossed(from, car, lineExtra)) started = true;
    if (started && checkpoint < 3 && track.checks[checkpoint].crossed(from, car, lineExtra)) ++checkpoint;
    if (started && checkpoint == 3 && track.start.crossed(from, car, lineExtra)) {
      finished = ++laps >= goal;
      if (!finished) {
        checkpoint = 0;
        shortcut = rewarded = false;
      }
    }

    // Outside wall contact cancels the apex bonus for this pass.
    const Point apex = car - track.apex;
    if (!rewarded && checkpoint == 2 && dot(apex, apex) < 25 * 25 && !offRoad && !bumpMs && speed > 40) {
      rewarded = true;
      if (charges < 3) ++charges;
    }
    tickTimers(ms);
  }
};
} // namespace Switchback
