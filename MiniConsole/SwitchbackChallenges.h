#pragma once
#include <stddef.h>
#include "SwitchbackSprint.h"

namespace Switchback {
constexpr char CodeAlphabet[] = "0123456789ABCDEFGHJKMNPQRSTVWXYZ";
constexpr uint8_t CodeLength = 6;
constexpr uint32_t CourseSeedMask = (1u << 23) - 1;
static_assert(CarCount == 4, "The challenge code stores two bits for the car");

struct Challenge {
  uint32_t seed = 0;
  CarId car = CarId::Classic;
};

inline uint8_t codeCheck(uint32_t value) {
  uint32_t check = 23; // Version 2 uses the narrower Endless road and shorter clock.
  for (int i = 0; i < 25; ++i) {
    const bool mix = (check ^ value) & 1;
    check >>= 1;
    if (mix) check ^= 0x14;
    value >>= 1;
  }
  return check;
}

inline void writeCode(Challenge challenge, char (&text)[CodeLength + 1]) {
  if (!challenge.seed) challenge.seed = 1;
  const uint32_t value = ((challenge.seed & CourseSeedMask) << 2) | uint8_t(challenge.car);
  uint32_t code = (value << 5) | codeCheck(value);
  for (uint8_t i = CodeLength; i > 0; --i) {
    text[i - 1] = CodeAlphabet[code & 31];
    code >>= 5;
  }
  text[CodeLength] = '\0';
}

inline bool readCode(const char (&text)[CodeLength + 1], Challenge &challenge) {
  uint32_t code = 0;
  for (uint8_t i = 0; i < CodeLength; ++i) {
    uint8_t digit = 0;
    while (digit < 32 && CodeAlphabet[digit] != text[i]) ++digit;
    if (digit == 32) return false;
    code = (code << 5) | digit;
  }
  const uint32_t value = code >> 5;
  const uint32_t seed = value >> 2;
  if (!seed || text[CodeLength] || codeCheck(value) != (code & 31)) return false;
  challenge = {seed, CarId(value & 3)};
  return true;
}

struct Ghost {
  static constexpr uint16_t FirstInterval = 256;
  static constexpr uint8_t Capacity = 192;
  static constexpr uint32_t Version = 0x31485547;
  uint32_t tag = Version;
  uint32_t lapMs = 0;
  uint16_t interval = FirstInterval;
  uint8_t count = 0;
  CarId car = CarId::Classic;
  struct Sample { uint8_t bytes[3]; };
  Sample samples[Capacity]{};

  size_t size() const { return offsetof(Ghost, samples) + size_t(count) * sizeof(Sample); }

  bool valid(size_t bytes) const {
    return tag == Version && uint8_t(car) < CarCount && count >= 2 && count <= Capacity &&
           interval >= FirstInterval && interval <= 8192 && (interval & (interval - 1)) == 0 &&
           bytes == size() && lapMs >= uint32_t(count - 1) * interval && lapMs < uint32_t(count) * interval;
  }

  void record(const Trial &trial) {
    if (!trial.started || trial.elapsed < uint32_t(count) * interval) return;
    if (count == Capacity) {
      if (interval == 8192) return;
      for (uint8_t i = 0; i < Capacity / 2; ++i) samples[i] = samples[2 * i];
      count /= 2;
      interval *= 2;
    }
    constexpr float Turn = 6.28318530718f;
    const unsigned x = unsigned(clamp(trial.car.x + 0.5f, 0, 1023));
    const unsigned y = unsigned(clamp(trial.car.y + 0.5f, 0, 1023));
    const int heading = int(std::lround(angle(trial.heading) * 16 / Turn));
    const uint32_t packed = x | (y << 10) | (uint32_t(heading & 15) << 20);
    samples[count++] = {{uint8_t(packed), uint8_t(packed >> 8), uint8_t(packed >> 16)}};
  }

  void unpack(uint8_t index, Point &position, float &heading) const {
    const auto &b = samples[index].bytes;
    const uint32_t packed = uint32_t(b[0]) | (uint32_t(b[1]) << 8) | (uint32_t(b[2]) << 16);
    position = {float(packed & 1023), float((packed >> 10) & 1023)};
    heading = float(packed >> 20) * (6.28318530718f / 16);
  }

  bool view(uint32_t elapsed, Trial &out) const {
    if (!lapMs || count < 2 || elapsed >= lapMs) return false;
    uint32_t index = elapsed / interval;
    if (index >= count - 1u) {
      unpack(count - 1, out.car, out.heading);
    } else {
      Point later;
      float laterHeading;
      unpack(uint8_t(index), out.car, out.heading);
      unpack(uint8_t(index + 1), later, laterHeading);
      const float blend = float(elapsed % interval) / interval;
      out.car = out.car + (later - out.car) * blend;
      out.heading = angle(out.heading + angle(laterHeading - out.heading) * blend);
    }
    out.carId = car;
    return true;
  }
};
} // namespace Switchback
