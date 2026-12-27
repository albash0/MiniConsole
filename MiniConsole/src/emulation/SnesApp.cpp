#if defined(MINICONSOLE_TFT114) && !defined(MINICONSOLE_LEGACY_DOOM)
#include "SnesApp.h"
#include "SnesScale.h"
#include <Arduino.h>
#include <esp_heap_caps.h>

extern "C" {
bool miniSnesStart(const uint8_t *rom, size_t bytes, bool hirom);
void miniSnesStop();
uint32_t miniSnesPeriod();
const uint16_t *miniSnesFrame(uint16_t keys, bool render, int *width, int *height);
}

namespace SnesApp {
Cartridge::Info cart{};
const char *error = nullptr;
namespace {
uint16_t *output = nullptr;
FrameScale<Width, Height> scaler;
#ifdef MINICONSOLE_USB_BENCH
uint8_t *probe = nullptr;
uint32_t coreMicros = 0, scaleMicros = 0;
#endif
uint32_t nextFrame = 0, total = 0, drawn = 0;
uint16_t buttonMask = 0, pulse = 0;
uint8_t pulseFrames = 0, skipped = 0;
bool clear = false;
}

void refresh() { cart = SnesCartridge::readInfo(); error = nullptr; }

static bool boot(const uint8_t *rom, size_t size, bool hirom) {
  output = static_cast<uint16_t *>(heap_caps_malloc(Width * Height * 2, MALLOC_CAP_SPIRAM));
  if (!output || !miniSnesStart(rom, size, hirom)) {
    free(output); output = nullptr;
    error = "Could not start SNES core.";
    return false;
  }
  total = drawn = 0;
#ifdef MINICONSOLE_USB_BENCH
  coreMicros = scaleMicros = 0;
#endif
  resume(0);
  Serial.printf("SNES started %u bytes, PSRAM free=%u\n", unsigned(size), ESP.getFreePsram());
  return true;
}

bool start() {
  bool hirom = false;
  const uint8_t *rom = SnesCartridge::open(cart, hirom);
  if (!rom) { error = "ROM unreadable. Upload it again."; return false; }
  if (boot(rom, cart.size, hirom)) return true;
  SnesCartridge::close();
  return false;
}

#ifdef MINICONSOLE_USB_BENCH
bool startProbe() {
  probe = static_cast<uint8_t *>(heap_caps_malloc(0x10000, MALLOC_CAP_SPIRAM));
  if (!probe) return false;
  memset(probe, 0xea, 0x10000);
  const uint8_t program[] = {
    0x78,0xd8,                     // SEI; CLD
    0xa9,0x80,0x8d,0x00,0x21,      // blank during setup
    0xa9,0x01,0x8d,0x00,0x42,      // enable automatic joypad reads
    0xa9,0x0f,0x8d,0x00,0x21,      // full brightness
    0x9c,0x21,0x21,                // backdrop palette index
    0xad,0x18,0x42,0x29,0x80,      // A toggles from red to blue
    0xf0,0x04,0xa9,0x00,0x80,0x02,0xa9,0x1f,
    0x8d,0x22,0x21,
    0xad,0x18,0x42,0x29,0x80,
    0xf0,0x04,0xa9,0x7c,0x80,0x02,0xa9,0x00,
    0x8d,0x22,0x21,0x80,0xdb
  };
  memcpy(probe, program, sizeof(program));
  memset(probe + 0x7fc0, 0, 0x40);
  memcpy(probe + 0x7fc0, "MINICONSOLE PROBE", 17);
  probe[0x7fd5] = 0x20; probe[0x7fd7] = 5; probe[0x7fd9] = 1;
  probe[0x7fdc] = probe[0x7fdd] = 0xff;
  probe[0x7ffd] = 0x80;
  if (boot(probe, 0x8000, false)) return true;
  free(probe); probe = nullptr;
  return false;
}
#endif

void stop() {
  if (!output) return;
  miniSnesStop();
#ifdef MINICONSOLE_USB_BENCH
  free(probe); probe = nullptr;
#endif
  SnesCartridge::close();
  free(output); output = nullptr;
}

void setButtons(uint16_t keys) { buttonMask = keys; }
void resume(uint16_t virtualButton) {
  nextFrame = micros();
  skipped = 0; buttonMask = 0; pulse = virtualButton; pulseFrames = virtualButton ? 8 : 0; clear = true;
}

bool frame(uint32_t now, bool flipped) {
  if (!output || int32_t(now - nextFrame) < 0) return false;
  const uint32_t period = miniSnesPeriod();
  const bool render = skipped >= 2 || int32_t(now - nextFrame) < int32_t(period);
  nextFrame += period;
  if (int32_t(now - nextFrame) > int32_t(period * 4)) nextFrame = now - period;
  int w, h;
#ifdef MINICONSOLE_USB_BENCH
  const uint32_t begin = micros();
#endif
  const auto *source = miniSnesFrame(buttonMask | pulse, render, &w, &h);
#ifdef MINICONSOLE_USB_BENCH
  const uint32_t scaledAt = micros();
  coreMicros += scaledAt - begin;
#endif
  if (pulseFrames && !--pulseFrames) pulse = 0;
  ++total;
  if (!render) { ++skipped; return false; }
  skipped = 0;
  ++drawn;
  scaler.copy(output, source, 512, w, h, flipped);
#ifdef MINICONSOLE_USB_BENCH
  scaleMicros += micros() - scaledAt;
#endif
  return true;
}

uint16_t *pixels() { return output; }
bool clearPillars() { const bool result = clear; clear = false; return result; }
void status() {
  Serial.printf("SNES active=%u frames=%lu drawn=%lu psram=%u center=%04X\n",
      output != nullptr, (unsigned long)total, (unsigned long)drawn, ESP.getFreePsram(),
      output && drawn ? output[Height / 2 * Width + Width / 2] : 0);
#ifdef MINICONSOLE_USB_BENCH
  Serial.printf("SNES average core=%lu us/frame, scaling=%lu us/drawn frame\n",
      (unsigned long)(total ? coreMicros / total : 0), (unsigned long)(drawn ? scaleMicros / drawn : 0));
#endif
}
}
#endif
