#pragma once
#include <stdint.h>

namespace TFTInput {
constexpr uint8_t KeyCount = 6;
constexpr uint8_t DebounceMs = 10;

// Each sample stores all six buttons so presses debounced together remain a chord.
struct Edge {
  uint8_t held = 0;
  uint32_t at = 0;
};

struct Queue {
  static constexpr uint8_t Capacity = 32;
  uint8_t raw = 0, stable = 0;
  uint32_t changed[KeyCount]{};
  Edge edges[Capacity]{};
  uint8_t next = 0, count = 0;

  void reset() {
    raw = stable = next = count = 0;
    for (auto &at : changed) at = 0;
  }

  void sample(uint8_t reading, uint32_t now) {
    if (reading == raw && reading == stable) return;
    const uint8_t previouslyStable = stable;
    for (uint8_t i = 0; i < KeyCount; ++i) {
      const uint8_t bit = 1u << i;
      if ((reading ^ raw) & bit) changed[i] = now;
      if (((reading ^ stable) & bit) && now - changed[i] >= DebounceMs)
        stable ^= bit;
    }
    raw = reading;
    if (stable == previouslyStable) return;
    edges[next] = {stable, now};
    next = (next + 1) % Capacity;
    if (count < Capacity) ++count;
  }

  bool take(Edge &edge) {
    if (!count) return false;
    edge = edges[(next + Capacity - count) % Capacity];
    --count;
    return true;
  }
};
} // namespace TFTInput
