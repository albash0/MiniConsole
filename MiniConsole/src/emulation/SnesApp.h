#pragma once
#include "SnesCartridge.h"

namespace SnesApp {
enum Key : uint16_t {
  R = 1 << 4, L = 1 << 5, X = 1 << 6, A = 1 << 7, Right = 1 << 8, Left = 1 << 9,
  Down = 1 << 10, Up = 1 << 11, Start = 1 << 12, Select = 1 << 13, Y = 1 << 14, B = 1 << 15
};
constexpr int Width = 180, Height = 135;
extern Cartridge::Info cart;
extern const char *error;
void refresh();
bool start();
void stop();
void setButtons(uint16_t keys);
void resume(uint16_t pulse);
bool frame(uint32_t now, bool flipped);
uint16_t *pixels();
bool clearPillars();
void status();
#ifdef MINICONSOLE_USB_BENCH
bool startProbe();
#endif
}
