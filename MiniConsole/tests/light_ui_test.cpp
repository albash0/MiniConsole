#include "../MiniConsole.ino"
#include <cassert>

void press(Key key, bool repeat = false) {
  for (auto &button : buttons) button = Button{};
  buttons[key].pressed = !repeat;
  buttons[key].repeated = repeat;
  handleInput(clockNow += 25);
}

void checkLibrary() {
  char name[ConsoleIdentity::NAME_SIZE] = "Test Name";
  prefs.putBytes(CONSOLE_NAME_KEY, name, sizeof(name));
  loadConsoleName();
  changeScreen(HOME);
  flipped = false;
  render(clockNow);
#ifdef MINICONSOLE_TFT114
  auto &canvas = oled.nativeCanvas();
  const int right = canvas.width() - 4, y = canvas.height() - 11;
  const uint16_t bg = TFTUI::BG;
#else
  auto &canvas = oled;
  const int right = canvas.width() - 2, y = 57;
  const uint16_t bg = BLACK;
#endif
  const int left = right - int(strlen(FIRMWARE_VERSION)) * 6;
  GFXcanvas1 expected(canvas.width(), canvas.height());
  expected.setCursor(left, y);
  expected.print(FIRMWARE_VERSION);
  for (int x = left; x < right; ++x) for (int row = y; row < y + 7; ++row)
    assert(bool(canvas.getPixel(x, row) != bg) == expected.getPixel(x, row));

  uint16_t title[90 * 20];
  for (int row = 0; row < 20; ++row) for (int x = 0; x < 90; ++x)
    title[row * 90 + x] = canvas.getPixel(x, row);
  strcpy(consoleName, "Rail Yard");
  render(clockNow);
  bool different = false;
  for (int row = 0; row < 20; ++row) for (int x = 0; x < 90; ++x)
    different |= title[row * 90 + x] != canvas.getPixel(x, row);
  assert(different);
}

int main() {
  Preferences::flash.clear();
  setup();
  assert(rgbPin == 48 && rgbRed == 0 && rgbGreen == 0 && rgbBlue == 0);
  checkLibrary();
  press(B);
  assert(screen == SYSTEM_MENU);
#ifdef MINICONSOLE_TFT114
  systemItem = SYSTEM_SETTINGS;
  press(A);
  assert(screen == SETTINGS);
  settingItem = wirelessSettingItem();
  press(DOWN);
  assert(settingItem == toolsSettingItem());
#else
  press(UP);
  assert(systemItem==SYSTEM_TOOLS);
#endif
  press(A);
  assert(screen == TOOLS_SCREEN);
  press(A);
  assert(screen == LIGHT_APP);
  render(clockNow);
#ifdef MINICONSOLE_TFT114
  assert(oled.nativeCanvas().getPixel(8, 36) == TFTUI::ACCENT);
  assert(oled.nativeCanvas().getPixel(8, 58) == TFTUI::BG);
#else
  assert(oled.getPixel(90, 17) && !oled.getPixel(90, 27));
#endif
  press(A);
  assert(rgbRed == 63 && rgbGreen == 61 && rgbBlue == 55);
  press(DOWN);
  render(clockNow);
#ifdef MINICONSOLE_TFT114
  assert(oled.nativeCanvas().getPixel(8, 36) == TFTUI::BG);
  assert(oled.nativeCanvas().getPixel(8, 58) == TFTUI::ACCENT);
#else
  assert(!oled.getPixel(90, 17) && oled.getPixel(90, 27));
#endif
  press(RIGHT);
  assert(ConsoleLight::current.color == 1 && rgbRed == 63 && !rgbGreen && !rgbBlue);
  press(DOWN);
  press(RIGHT, true);
  assert(rgbRed == 127 && prefs.getBytesLength(ConsoleLight::KEY) == 0);
  press(B);
  assert(screen == TOOLS_SCREEN);
  press(B);
#ifdef MINICONSOLE_TFT114
  assert(screen == SETTINGS && settingItem == toolsSettingItem());
#else
  assert(screen == SYSTEM_MENU);
#endif
  assert(prefs.getUShort(ConsoleLight::KEY, 0xffff) == ConsoleLight::current.packed());
  setup();
  assert(ConsoleLight::current.enabled && rgbRed == 127 && !rgbGreen && !rgbBlue);
  assert(!strcmp(consoleName, "Test Name"));
  ConsoleLight::open();
  press(A);
  assert(rgbRed == 0);
  Preferences::failNextWrite = true;
  press(B);
  assert(screen == LIGHT_APP && ConsoleLight::saveFailed);
  press(B);
  assert(screen == TOOLS_SCREEN);
  assert(!ConsoleLight::Settings::unpack(prefs.getUShort(ConsoleLight::KEY, 0xffff)).enabled);
  press(DOWN);
  press(A);
  assert(screen == ESPLIGHTS_SCREEN && BattleRadio::running && BattleRadio::activeProfile.channel == 1);
  press(RIGHT);
  assert(EspLightsApp::target == EspLights::ReceiverL && !EspLightsApp::pending);
  press(DOWN);
  press(LEFT);
  assert(EspLightsApp::zone == 2);
  press(DOWN);
  press(RIGHT);
  assert(EspLightsApp::drafts[EspLights::ReceiverL][2].mode == EspLights::Stable);
  press(A);
  assert(EspLightsApp::queued.target == EspLights::ReceiverL &&
         EspLightsApp::queued.zone == 2 && EspLightsApp::queued.mode == EspLights::Stable);
  press(B);
  assert(screen == TOOLS_SCREEN && !BattleRadio::running && !EspLightsApp::pending);

  prefs.putUShort(ConsoleLight::KEY, 0xffff);
  setup();
  assert(!ConsoleLight::current.enabled && ConsoleLight::current.level == 2 && rgbRed == 0);
  puts("Light app: entry, pin, immediate power/color/brightness, retry, reboot, console title and version footer passed.");
}
