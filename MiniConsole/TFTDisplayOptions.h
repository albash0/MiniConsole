#pragma once
namespace TFTDisplayOptions {
uint8_t brightness = 100;
bool dimmed = false, saveFailed = false;

void load() {
  const uint8_t stored = storageReady ? prefs.getUChar("tftBrightness", 100) : 100;
  brightness = stored >= 10 && stored <= 100 && stored % 10 == 0 ? stored : 100;
  dimmed = saveFailed = false;
  oled.setBrightness(brightness);
}

void dim(bool enabled) {
  if (dimmed == enabled) return;
  dimmed = enabled;
  oled.setBrightness(enabled ? brightness / 3 : brightness);
}

void adjust(int direction, bool retry, uint32_t now) {
  const int proposed = int(brightness) + 10 * direction;
  const uint8_t next = proposed < 10 ? 10 : proposed > 100 ? 100 : proposed;
  if (!(retry && saveFailed) && next == brightness) return;
  if (!(retry && saveFailed)) brightness = next;
  oled.setBrightness(dimmed ? brightness / 3 : brightness);
  saveFailed = !storageReady || prefs.putUChar("tftBrightness", brightness) != sizeof(brightness);
  playSound(saveFailed ? Sound::Error : Sound::Confirm, now);
}
} // namespace TFTDisplayOptions
