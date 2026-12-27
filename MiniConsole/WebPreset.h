#pragma once

// The installer fills this record inside an unsigned ESP application image.
static const char webPresetData[] __attribute__((used)) =
    "MCPRESETv1::DATA"
    "\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0";
constexpr char WEB_GAMES_KEY[] = "webGames";
#ifdef MINICONSOLE_RAIL_GAMES
constexpr char WEB_ARCADE_KEY[] = "webArcade";
#endif
#ifdef MINICONSOLE_HOST_TEST
uint8_t testWebPresetData[20]{};
#endif

void loadWebPreset() {
  if (!storageReady) return;
#ifdef MINICONSOLE_HOST_TEST
  const volatile uint8_t *p = testWebPresetData;
#else
  const volatile uint8_t *p = reinterpret_cast<const volatile uint8_t *>(webPresetData) + 16;
#endif
  uint32_t id = 0;
  for (int i = 0; i < 4; ++i) id |= uint32_t(p[i]) << (8 * i);
  if (!id || prefs.getUInt("webPreset", 0) == id) return;
  uint8_t flags = p[6];
  bool saved = true;
  if (flags & 1) {
    uint16_t mask = p[4] | (uint16_t(p[5]) << 8);
    if (mask) saved &= prefs.putUShort(WEB_GAMES_KEY, mask) == sizeof(mask);
#ifdef MINICONSOLE_RAIL_GAMES
    if (mask && (flags & 128)) saved &= prefs.putUInt(WEB_ARCADE_KEY, id) == sizeof(id);
#endif
  }
  if (flags & 2) {
    char name[ConsoleIdentity::NAME_SIZE];
    for (unsigned i = 0; i < sizeof(name); ++i) name[i] = p[8 + i];
    if (ConsoleIdentity::validName(name)) saved &= prefs.putBytes(CONSOLE_NAME_KEY, name, sizeof(name)) == sizeof(name);
  }
#ifdef MINICONSOLE_TFT114
  if ((flags & 4) && p[7] < UITheme::PRESET_COUNT) {
    uint8_t theme[UITheme::RECORD_SIZE];
    UITheme::encode(UITheme::preset(p[7]), theme);
    saved &= prefs.putBytes("theme", theme, sizeof(theme)) == sizeof(theme);
  }
#endif
  if (flags & 8) saved &= prefs.putBool("muted", !(flags & 16)) == sizeof(bool);
  if (flags & 32) saved &= prefs.putBool("musicOn", flags & 64) == sizeof(bool);
  if (saved) prefs.putUInt("webPreset", id);
}
