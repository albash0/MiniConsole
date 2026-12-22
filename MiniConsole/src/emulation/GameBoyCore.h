#pragma once
#include <stddef.h>
#include <stdint.h>

namespace GameBoyCore {
constexpr int Width = 150;
constexpr int Height = 135;

enum Button : uint8_t {
  A = 1, B = 2, Select = 4, Start = 8, Right = 16, Left = 32, Up = 64, Down = 128
};

struct Core;
Core *create(const uint8_t *rom, size_t bytes);
void destroy(Core *core);
bool frame(Core *core, uint8_t buttons, bool draw, bool flipped);
bool color(const Core *core);
uint16_t *pixels(Core *core);
uint8_t *saveData(Core *core);
size_t saveSize(const Core *core);
bool saveDirty(const Core *core);
void markSaved(Core *core);
}
