#if defined(MINICONSOLE_TFT114) || defined(MINICONSOLE_EMULATOR_TEST)
#include "GameBoyCore.h"
#include <setjmp.h>
#include <stdlib.h>
#include <string.h>
#ifndef MINICONSOLE_EMULATOR_TEST
#include <esp_heap_caps.h>
#endif

#define ENABLE_SOUND 0
#define WALNUT_FULL_GBC_SUPPORT 1
#include "walnut_cgb.h"

namespace GameBoyCore {
struct Core {
  gb_s gb;
  const uint8_t *rom;
  size_t romSize;
  uint8_t *ram;
  size_t ramSize;
  bool dirty, flipped, drewLine;
  jmp_buf errorReturn;
  uint16_t display[Width * Height];
};

static void *allocate(size_t n, bool preferInternal = false) {
#ifdef MINICONSOLE_EMULATOR_TEST
  return calloc(1, n);
#else
  if (preferInternal) {
    void *memory = heap_caps_calloc(1, n, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
    if (memory) return memory;
  }
  return heap_caps_calloc(1, n, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
#endif
}
static Core &context(gb_s *gb) { return *static_cast<Core *>(gb->direct.priv); }

static uint8_t readRom(gb_s *gb, uint_fast32_t address) {
  const auto &s = context(gb);
  return address < s.romSize ? s.rom[address] : 0xff;
}
static uint16_t read16(gb_s *gb, uint_fast32_t address) {
  return readRom(gb, address) | uint16_t(readRom(gb, address + 1)) << 8;
}
static uint32_t read32(gb_s *gb, uint_fast32_t address) {
  return read16(gb, address) | uint32_t(read16(gb, address + 2)) << 16;
}
static uint8_t readRam(gb_s *gb, uint_fast32_t address) {
  auto &s = context(gb);
  return address < s.ramSize ? s.ram[address] : 0xff;
}
static void writeRam(gb_s *gb, uint_fast32_t address, uint8_t data) {
  auto &s = context(gb);
  if (address < s.ramSize && s.ram[address] != data) {
    s.ram[address] = data;
    s.dirty = true;
  }
}
static void onError(gb_s *gb, gb_error_e, uint16_t) {
  longjmp(context(gb).errorReturn, 1);
}
static void drawLine(gb_s *gb, const uint8_t *pixels, uint_fast8_t line) {
  if (line >= 144) return;
  auto &s = context(gb);
  const int y = (line * Height + 143) / 144;
  if (y >= Height || y * 144 / Height != line) return;
  static constexpr uint16_t dmg[] = {0xdf79, 0xa615, 0x4bd0, 0x1986};
  uint16_t *dest = s.display + (s.flipped ? Height - 1 - y : y) * Width;
  for (int x = 0; x < Width; ++x) {
    const uint8_t index = pixels[x * 160 / Width];
    dest[s.flipped ? Width - 1 - x : x] =
        gb->cgb.cgbMode ? gb->cgb.fixPalette[index & 63] : dmg[index & 3];
  }
  s.drewLine = true;
}

Core *create(const uint8_t *rom, size_t bytes) {
  if (!rom || bytes < 0x150) return nullptr;
  auto *s = static_cast<Core *>(allocate(sizeof(Core), true));
  if (!s) return nullptr;
  s->rom = rom;
  s->romSize = bytes;
  if (setjmp(s->errorReturn) || gb_init(&s->gb, readRom, read16, read32, readRam, writeRam, onError, s) != GB_INIT_NO_ERROR ||
      gb_get_save_size_s(&s->gb, &s->ramSize) < 0) {
    destroy(s);
    return nullptr;
  }
  if (s->ramSize) {
    s->ram = static_cast<uint8_t *>(allocate(s->ramSize));
    if (!s->ram) {
      destroy(s);
      return nullptr;
    }
    memset(s->ram, 0xff, s->ramSize);
  }
  gb_init_lcd(&s->gb, drawLine);
  return s;
}
void destroy(Core *core) {
  if (!core) return;
  free(core->ram);
  free(core);
}
bool frame(Core *s, uint8_t buttons, bool draw, bool flipped) {
  s->flipped = flipped;
  uint8_t joypad = uint8_t(~buttons);
  if (joypad != s->gb.direct.joypad) {
    s->gb.direct.joypad = joypad;
    // Refresh P1 even while the ROM holds a group selected, including when
    // it is waiting for a joypad interrupt instead of issuing more writes.
    __gb_write(&s->gb, 0xff00, s->gb.hram_io[IO_JOYP]);
  }
  s->gb.display.lcd_draw_line = draw ? drawLine : nullptr;
  s->drewLine = false;
  if (setjmp(s->errorReturn)) return false;
  gb_run_frame_dualfetch(&s->gb);
  if (draw && !s->drewLine && !(s->gb.hram_io[IO_LCDC] & LCDC_ENABLE)) {
    for (auto &pixel : s->display) pixel = s->gb.cgb.cgbMode ? 0xffff : 0xdf79;
  }
  return true;
}
bool color(const Core *s) { return s->gb.cgb.cgbMode; }
uint16_t *pixels(Core *s) { return s->display; }
uint8_t *saveData(Core *s) { return s->ram; }
size_t saveSize(const Core *s) { return s->ramSize; }
bool saveDirty(const Core *s) { return s->dirty; }
void markSaved(Core *s) { s->dirty = false; }
}
#endif
