#ifdef MINICONSOLE_TFT114
#include "EmulatorApp.h"
#include "RomUpload.h"
#include <Arduino.h>
#include <esp_heap_caps.h>

namespace EmulatorApp {
namespace {
Cartridge::Info info{};
GameBoyCore::Core *core;
const char *notice;
uint32_t nextFrame, gameFrames, shownFrames, lastSave, slowestUs;
uint8_t buttons, virtualKey, virtualFrames;
bool pillars, uploadActive;
constexpr uint32_t FrameUs = 16743;
constexpr uint32_t SavePeriodMs = 15000;

void closeGame() {
  GameBoyCore::destroy(core);
  core = nullptr;
  Cartridge::close();
}

bool save() {
  if (!core || !GameBoyCore::saveDirty(core)) return true;
  size_t bytes = GameBoyCore::saveSize(core);
  if (bytes > Cartridge::SaveLimit) return true;
  if (!Cartridge::storeSave(info.crc, GameBoyCore::saveData(core), bytes)) return false;
  GameBoyCore::markSaved(core);
  return true;
}
}

void refresh() { info = Cartridge::readInfo(); notice = nullptr; }
const Cartridge::Info &cartridge() { return info; }
const char *message() { return notice; }

bool startGame() {
  const uint8_t *rom = Cartridge::open(info);
  if (!rom) {
    notice = info.size ? "ROM unreadable. Upload again." : "Upload a ROM to play.";
    return false;
  }
  core = GameBoyCore::create(rom, info.size);
  if (!core) {
    Cartridge::close();
    notice = "This cartridge could not start.";
    return false;
  }
  Cartridge::loadSave(info.crc, GameBoyCore::saveData(core), GameBoyCore::saveSize(core));
  notice = nullptr;
  gameFrames = shownFrames = slowestUs = 0;
  lastSave = millis();
  resume();
  Serial.printf("GB_PLAY color=%u bytes=%lu ram=%lu psram=%lu\n",
    GameBoyCore::color(core), (unsigned long)info.size, (unsigned long)GameBoyCore::saveSize(core),
    (unsigned long)heap_caps_get_free_size(MALLOC_CAP_SPIRAM));
  return true;
}

void resume(uint8_t virtualButton) {
  buttons = 0;
  virtualKey = virtualButton;
  virtualFrames = virtualButton ? 8 : 0;
  nextFrame = micros();
  pillars = true;
}
void setButtons(uint8_t value) { buttons = value; }
bool active() { return core; }
uint16_t *pixels() { return GameBoyCore::pixels(core); }
bool clearPillars() { bool clear = pillars; pillars = false; return clear; }

bool update(uint32_t now, bool flipped) {
  if (!core || int32_t(now - nextFrame) < 0) return false;
  // Emulate at the cartridge's original speed. Draw every second frame so
  // transferring pixels does not consume the budget of every emulated frame.
  const bool draw = (gameFrames & 1) == 0 || pillars;
  if (int32_t(now - nextFrame) > 2 * int32_t(FrameUs)) nextFrame = now;
  nextFrame += FrameUs;
  const uint8_t pressed = buttons | (virtualFrames ? virtualKey : 0);
  if (virtualFrames) --virtualFrames;
  if (!GameBoyCore::frame(core, pressed, draw, flipped)) {
    save();
    closeGame();
    notice = "Cartridge stopped unexpectedly.";
    return false;
  }
  uint32_t elapsed = micros() - now;
  if (elapsed > slowestUs) slowestUs = elapsed;
  ++gameFrames;
  if (draw) ++shownFrames;
  uint32_t ms = millis();
  if (ms - lastSave >= SavePeriodMs) {
    lastSave = ms;
    save();
  }
  return draw;
}

bool leaveGame() {
  if (!save()) { notice = "Save failed. A to retry."; return false; }
  closeGame();
  notice = nullptr;
  return true;
}
bool startUpload() {
  uploadActive = RomUpload::start();
  notice = uploadActive ? nullptr : "Could not start Wi-Fi.";
  if (uploadActive) Serial.printf("GB_UPLOAD ready network=%s\n", RomUpload::network());
  return uploadActive;
}
void stopUpload() { RomUpload::stop(); uploadActive = false; refresh(); }
const char *network() { return RomUpload::network(); }
const char *password() { return RomUpload::password(); }
void status() {
#ifdef MINICONSOLE_USB_BENCH
  // The network password is displayed on-device.
  if (core && GameBoyCore::saveSize(core)) Serial.printf("GB_SRAM first=%02X\n", GameBoyCore::saveData(core)[0]);
  Serial.printf("GB_STATE active=%u upload=%u rom=%lu crc=%08lx frames=%lu drawn=%lu slowest=%lu title=%s\n",
    core != nullptr, uploadActive, (unsigned long)info.size, (unsigned long)info.crc,
    (unsigned long)gameFrames, (unsigned long)shownFrames, (unsigned long)slowestUs, info.title);
#endif
}
}
#endif
