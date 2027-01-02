#include "../MiniConsole.ino"
#include <cassert>

static void press(Key key, uint32_t now) {
  for (auto &button : buttons) button = Button{};
  buttons[key].pressed = true;
  clockNow = now;
  handleInput(now);
}

int main() {
  Preferences::flash.clear();
  setup();
  assert(libraryPages() == GAME_COUNT && gameVisible(SNAKE));
  prefs.putUInt("blocksBestGB", 42);
  testWebPresetData[0] = 7;
  testWebPresetData[4] = (1 << BLOCKS) | (1 << SOKOBAN);
  testWebPresetData[5] = 2;  // Retired game bit from earlier installers.
  testWebPresetData[6] = 1 | 2 | 4 | 8 | 32 | 64;
  testWebPresetData[7] = 6;
  memcpy(testWebPresetData + 8, "Game Night", 11);
  setup();
  assert(!strcmp(consoleName, "Game Night") && soundMuted && musicEnabled);
#ifdef MINICONSOLE_TFT114
  assert(menuTheme.preset == 6);
#endif
#ifdef MINICONSOLE_TFT114
#ifdef MINICONSOLE_RAIL_GAMES
  constexpr uint8_t presetPages=8;
  assert(gameVisible(FUSE_YARD)&&gameVisible(REDLINE_RELAY));
#else
  constexpr uint8_t presetPages=6;
#endif
  assert(gameVisible(SWITCHBACK) && gameVisible(PONG));
#else
  constexpr uint8_t presetPages=4;
#endif
  assert(libraryPages() == presetPages);
  assert(blocksBest == 42 && !gameVisible(SNAKE));
#ifdef MINICONSOLE_TFT114
  changeScreen(SYSTEM_MENU);
  systemItem = SYSTEM_LIBRARY;
  press(A, 90);
#else
  changeScreen(HOME);
#endif
  assert(menuItem == BLOCKS);
  press(RIGHT, 100); assert(menuItem == SOKOBAN);
  press(RIGHT, 200); assert(menuItem == SALVAGE);
  press(RIGHT, 300); assert(menuItem == PINE_DIVIDE);
#ifdef MINICONSOLE_TFT114
  press(RIGHT, 325); assert(menuItem == SWITCHBACK);
  press(RIGHT, 327); assert(menuItem == PONG);
#endif
#ifdef MINICONSOLE_RAIL_GAMES
  press(RIGHT, 330); assert(menuItem == FUSE_YARD);
  press(RIGHT, 335); assert(menuItem == REDLINE_RELAY);
#endif
  press(RIGHT, 350); assert(menuItem == BLOCKS);
#ifdef MINICONSOLE_RAIL_GAMES
  press(LEFT, 360); assert(menuItem == REDLINE_RELAY);
  press(LEFT, 370); assert(menuItem == FUSE_YARD);
#endif
#ifdef MINICONSOLE_TFT114
  press(LEFT, 375); assert(menuItem == PONG);
  press(LEFT, 380); assert(menuItem == SWITCHBACK);
#endif
  press(LEFT, 400); assert(menuItem == PINE_DIVIDE);
  assert(visibleGameRank(SALVAGE) == 2);
  render(500);
  changeScreen(CONTROLS); controlsPage = SALVAGE;
  press(RIGHT, 600); assert(controlsPage == PINE_DIVIDE);
#ifdef MINICONSOLE_TFT114
  press(RIGHT, 625); assert(controlsPage == SWITCHBACK);
  press(RIGHT, 627); assert(controlsPage == PONG);
#endif
#ifdef MINICONSOLE_RAIL_GAMES
  press(RIGHT, 630); assert(controlsPage == FUSE_YARD);
  press(RIGHT, 640); assert(controlsPage == REDLINE_RELAY);
#endif
  press(RIGHT, 650); assert(controlsPage == GAME_COUNT);
  press(RIGHT, 700); assert(controlsPage == BLOCKS);
  press(RIGHT, 800); assert(controlsPage == SOKOBAN);

  char edit[ConsoleIdentity::NAME_SIZE] = "New Name";
  prefs.putBytes(CONSOLE_NAME_KEY, edit, sizeof(edit));
  prefs.putBool("muted", false);
  setup();
  assert(!strcmp(consoleName, "New Name") && !soundMuted && libraryPages() == presetPages);
  testWebPresetData[0] = 8;
  testWebPresetData[4] = 0;
  testWebPresetData[6] = 1;
  setup();
  assert(libraryPages() == GAME_COUNT && gameVisible(SNAKE) && !strcmp(consoleName, "New Name"));
#ifdef MINICONSOLE_TFT114
  // Earlier presets still discover the new game. Updated presets can hide it.
  for (bool selected : {false,true}) {
    ++testWebPresetData[0];
    testWebPresetData[4] = 1 << SNAKE;
    testWebPresetData[5] = (RACE_SELECTION_PRESENT | (selected ? RACE_MASK : 0)) >> 8;
    setup();
    assert(gameVisible(SWITCHBACK) == selected);
  }
#endif
  puts("Web preset applies once, preserves saves, and handles retired game bits in menus and controls.");
}
