#pragma once
#include <stdint.h>
#include <string.h>

namespace DecorativeLights {
struct Color {
  uint8_t red = 0, green = 0, blue = 0;

  bool operator==(const Color &other) const {
    return red == other.red && green == other.green && blue == other.blue;
  }
};

struct Step { uint16_t ms; Color color; };
constexpr uint8_t StepCount = 10, Christmas = 0, DefaultBrightness = 20, BrightnessStep = 10;
constexpr uint16_t TwinkleTickMs = 100, TwinkleLoopMs = 12000;
constexpr uint16_t FadeFrameMs = 20, FadeInMs = 300;
struct Pattern { uint8_t count; Step steps[StepCount]; };
constexpr const char *Names[] = {"Christmas Twinkle", "Northern Glow", "Candlelight"};
constexpr Pattern Patterns[] = {
  {},  // Christmas Twinkle generates its own steps on each follower.
  {8, {{1700,{0,27,82}}, {1200,{0,91,200}}, {1800,{0,191,173}}, {1600,{0,255,91}},
       {1500,{18,137,118}}, {1600,{91,55,246}}, {1600,{118,64,155}}, {1100,{18,36,91}}}},
  {10, {{2200,{143,40,0}}, {230,{247,96,8}}, {1800,{175,56,0}}, {420,{80,16,0}},
        {1650,{183,64,0}}, {150,{255,104,8}}, {680,{120,32,0}}, {1700,{199,72,8}},
        {260,{112,32,0}}, {1400,{151,40,0}}}}
};
constexpr uint8_t PatternCount = sizeof(Patterns) / sizeof(*Patterns);
enum Command : uint8_t { Preload = 1, Start, Ready, Running, Stop };
constexpr uint8_t PacketSize = 17 + StepCount * 5;

struct Packet {
  uint32_t session = 0, show = 0;
  uint16_t wait = 0;
  uint8_t preset = Christmas, brightness = DefaultBrightness;
  Command command = Preload;
  Pattern pattern{};
};
inline uint32_t get(const uint8_t *data, int bytes) {
  uint32_t result = 0;
  for (int i = 0; i < bytes; ++i) result |= uint32_t(data[i]) << (8 * i);
  return result;
}
inline void put(uint8_t *data, uint32_t value, int bytes) {
  for (int i = 0; i < bytes; ++i) data[i] = value >> (8 * i);
}
inline void encode(const Packet &p, uint8_t *data) {
  memset(data, 0, PacketSize);
  data[0] = 'L'; data[1] = 'T'; data[2] = 2; data[3] = p.command;
  put(data + 4, p.session, 4); put(data + 8, p.show, 4); put(data + 12, p.wait, 2);
  data[14] = p.preset; data[15] = p.pattern.count; data[16] = p.brightness;
  for (uint8_t i = 0; i < p.pattern.count; ++i) {
    const Step &s = p.pattern.steps[i];
    uint8_t *out = data + 17 + i * 5;
    put(out, s.ms, 2); out[2] = s.color.red; out[3] = s.color.green; out[4] = s.color.blue;
  }
}
inline bool decode(const uint8_t *data, uint8_t length, Packet &p) {
  if (length != PacketSize || data[0] != 'L' || data[1] != 'T' || data[2] != 2 ||
      data[3] < Preload || data[3] > Stop || data[14] >= PatternCount || data[15] > StepCount || data[16] > 100) return false;
  p = {};
  p.command = Command(data[3]); p.preset = data[14]; p.pattern.count = data[15]; p.brightness = data[16];
  p.session = get(data + 4, 4); p.show = get(data + 8, 4); p.wait = get(data + 12, 2);
  if (!p.session || !p.show) return false;
  if (p.command != Preload) return !p.pattern.count && (p.command == Start || p.command == Running ? p.wait <= 2500 : !p.wait);
  if (p.wait) return false;
  if (p.preset == Christmas) return p.pattern.count == 0;
  if (p.pattern.count == 0) return false;
  for (uint8_t i = 0; i < p.pattern.count; ++i) {
    const uint8_t *in = data + 17 + i * 5;
    const uint16_t ms = get(in, 2);
    if (ms < 100 || ms > 5000) return false;
    p.pattern.steps[i] = {ms, {in[2], in[3], in[4]}};
  }
  return true;
}

inline uint32_t duration(uint8_t preset, const Pattern &pattern) {
  if (preset == Christmas) return TwinkleLoopMs;
  uint32_t total = 0;
  for (uint8_t i = 0; i < pattern.count; ++i) total += pattern.steps[i].ms;
  return total;
}

inline uint8_t percentLevel(uint8_t value, uint8_t percent) { return (value * percent + 50) / 100; }
inline Color scale(Color color, uint8_t percent) {
  return {percentLevel(color.red, percent), percentLevel(color.green, percent), percentLevel(color.blue, percent)};
}

inline uint16_t fadeLevel(uint16_t elapsed, uint16_t duration) {
  const uint32_t t = uint32_t(elapsed) * 256 / duration;
  // Smoothstep eases in and out at each end of the transition.
  return (t * t * (768 - 2 * t) + 32768) >> 16;
}

struct Twinkle {
  enum Stage : uint8_t { Waiting, Brightening, Holding, Dimming };
  uint32_t next = 0, randomState = 1, fadeStarted = 0;
  uint16_t holdMs = 0, fadeOutMs = 0;
  Stage stage = Waiting;
  Color color{}, peak{};

  void start(uint32_t at, uint32_t seed) {
    *this = {};
    next = at;
    randomState = seed ? seed : 1;
  }

  uint32_t random() {
    randomState ^= randomState << 13;
    randomState ^= randomState >> 17;
    randomState ^= randomState << 5;
    return randomState;
  }

  void tick(uint8_t percent) {
    if (stage == Waiting) {
      if (!percent || random() % 3 == 0) { next += TwinkleTickMs; return; }
      constexpr Color colors[] = {{255,0,0}, {0,255,0}, {255,255,255}};
      peak = scale(colors[random() % 3], percent);
      holdMs = (6 + random() % 7) * TwinkleTickMs;
      fadeOutMs = 1500 - 7 * percent;
      stage = Brightening;
      fadeStarted = next;
      next += FadeFrameMs;
      return;
    }
    if (stage == Holding) {
      stage = Dimming;
      fadeStarted = next;
      next += FadeFrameMs;
      return;
    }

    const bool brightening = stage == Brightening;
    const uint16_t duration = brightening ? FadeInMs : fadeOutMs;
    const uint16_t elapsed = next - fadeStarted;
    const uint16_t progress = fadeLevel(elapsed, duration);
    const uint16_t level = brightening ? progress : 256 - progress;
    color = {
      uint8_t((peak.red * level + 128) >> 8),
      uint8_t((peak.green * level + 128) >> 8),
      uint8_t((peak.blue * level + 128) >> 8)
    };
    if (elapsed == duration) {
      stage = brightening ? Holding : Waiting;
      next += brightening ? holdMs : TwinkleTickMs;
    } else {
      const uint16_t remaining = duration - elapsed;
      next += remaining < FadeFrameMs ? remaining : FadeFrameMs;
    }
  }

  bool advance(uint32_t now, uint8_t percent) {
    if (int32_t(now - next) > 2000) {
      // Drop a stale pulse if the loop was blocked for longer than a fade.
      stage = Waiting;
      color = {};
      next = now;
      tick(percent);
      return true;
    }
    const Color previous = color;
    while (int32_t(now - next) >= 0) tick(percent);
    return !(color == previous);
  }
};

struct Playback {
  uint32_t next = 0;
  uint8_t step = 0;
  void start(uint32_t at) { next = at; step = 0; }
  bool due(uint32_t now) const { return int32_t(now - next) >= 0; }
  const Step *advance(const Pattern &pattern, uint32_t now) {
    const Step *current = nullptr;
    while (due(now) && step < pattern.count) {
      current = &pattern.steps[step++];
      next += current->ms;
    }
    return due(now) ? nullptr : current;
  }
};
}
