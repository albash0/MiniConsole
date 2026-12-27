#pragma once

namespace DecorativeApp { void open(); }

namespace ConsoleLight {
constexpr uint8_t PIN = 48;
constexpr char KEY[] = "caseLight";
enum Setting : uint8_t { POWER_ROW, COLOR_ROW, BRIGHTNESS_ROW, DECORATIVE_ROW, ROW_COUNT };
constexpr const char *LABELS[ROW_COUNT] = {"Power", "Color", "Brightness", "Decorative"};
struct Color { const char *name; uint8_t r, g, b; };
constexpr Color COLORS[] = {
  {"White", 255, 244, 220}, {"Red", 255, 0, 0}, {"Amber", 255, 92, 0}, {"Green", 0, 255, 0},
  {"Cyan", 0, 175, 255}, {"Blue", 0, 0, 255}, {"Violet", 125, 0, 255}, {"Pink", 255, 24, 105},
};
constexpr uint8_t LEVELS[] = {5, 10, 25, 50, 75, 100};
constexpr uint8_t COLOR_COUNT = sizeof(COLORS) / sizeof(COLORS[0]);
constexpr uint8_t LEVEL_COUNT = sizeof(LEVELS) / sizeof(LEVELS[0]);

struct Settings {
  uint8_t color = 0, level = 2;
  bool enabled = false;

  uint16_t packed() const { return (level << 4) | (color << 1) | enabled; }

  static Settings unpack(uint16_t word) {
    const uint8_t color = (word >> 1) & 7, level = (word >> 4) & 7;
    if (word >= 128 || color >= COLOR_COUNT || level >= LEVEL_COUNT) return {};
    return {color, level, bool(word & 1)};
  }

  void apply() const {
    const Color &preset = COLORS[color];
    const uint8_t percent = enabled ? LEVELS[level] : 0;
    rgbLedWrite(PIN, preset.r * percent / 100, preset.g * percent / 100, preset.b * percent / 100);
  }
};

Settings current;
uint16_t saved = 0;
uint8_t selected = 0;
bool saveFailed = false;

void load() {
  current = Settings::unpack(storageReady ? prefs.getUShort(KEY, 0xffff) : 0xffff);
  saved = current.packed();
  current.apply();
}

void open() {
  selected = POWER_ROW;
  saveFailed = false;
  changeScreen(LIGHT_APP);
}

void handle(uint32_t now) {
  if (buttons[B].pressed) {
    const uint16_t word = current.packed();
    if (word != saved) {
      if (storageReady && prefs.putUShort(KEY, word) == sizeof(word) && prefs.getUShort(KEY, 0xffff) == word) {
        saved = word;
      } else if (!saveFailed) {
        saveFailed = true;
        playSound(Sound::Error, now);
        return;
      }
    }
#ifdef MINICONSOLE_TFT114
    changeScreen(SETTINGS);
#else
    changeScreen(SYSTEM_MENU);
#endif
    return;
  }
  const int move = int(buttons[DOWN].pressed) - int(buttons[UP].pressed);
  if (move) {
    selected = (selected + ROW_COUNT + move) % ROW_COUNT;
    playSound(Sound::Navigate, now);
  }
  if (selected == DECORATIVE_ROW) {
    if (buttons[A].pressed) DecorativeApp::open();
    return;
  }
  const int delta = (buttons[RIGHT].pressed || buttons[RIGHT].repeated) -
                    (buttons[LEFT].pressed || buttons[LEFT].repeated);
  const uint16_t before = current.packed();
  if (buttons[A].pressed) current.enabled = !current.enabled;
  else if (delta) {
    if (selected == POWER_ROW) current.enabled = delta > 0;
    else if (selected == COLOR_ROW) current.color = (current.color + COLOR_COUNT + delta) % COLOR_COUNT;
    else {
      const int level = current.level + delta;
      if (level >= 0 && level < LEVEL_COUNT) current.level = level;
    }
  }
  if (current.packed() != before) {
    saveFailed = false;
    current.apply();
    playSound(Sound::Confirm, now);
  }
}

const char *value(uint8_t row, char (&brightness)[6]) {
  if (row == POWER_ROW) return current.enabled ? "On" : "Off";
  if (row == COLOR_ROW) return COLORS[current.color].name;
  if (row == DECORATIVE_ROW) return "Open";
  snprintf(brightness, sizeof(brightness), "%u%%", LEVELS[current.level]);
  return brightness;
}
}
