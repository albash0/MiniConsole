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
  assert(blocksBest == 42 && libraryPages() == 4 && !gameVisible(SNAKE));
  changeScreen(HOME);
  assert(menuItem == BLOCKS);
  press(RIGHT, 100); assert(menuItem == SOKOBAN);
  press(RIGHT, 200); assert(menuItem == SALVAGE);
  press(RIGHT, 300); assert(menuItem == PINE_DIVIDE);
  press(RIGHT, 350); assert(menuItem == BLOCKS);
  press(LEFT, 400); assert(menuItem == PINE_DIVIDE);
  assert(visibleGameRank(SALVAGE) == 2);
  render(500);
  changeScreen(CONTROLS); controlsPage = SALVAGE;
  press(RIGHT, 600); assert(controlsPage == PINE_DIVIDE);
  press(RIGHT, 650); assert(controlsPage == GAME_COUNT);
  press(RIGHT, 700); assert(controlsPage == BLOCKS);
  press(RIGHT, 800); assert(controlsPage == SOKOBAN);

  char edit[ConsoleIdentity::NAME_SIZE] = "New Name";
  prefs.putBytes(CONSOLE_NAME_KEY, edit, sizeof(edit));
  prefs.putBool("muted", false);
  setup();
  assert(!strcmp(consoleName, "New Name") && !soundMuted && libraryPages() == 4);
  testWebPresetData[0] = 8;
  testWebPresetData[4] = 0;
  testWebPresetData[6] = 1;
  setup();
  assert(libraryPages() == GAME_COUNT && gameVisible(SNAKE) && !strcmp(consoleName, "New Name"));
  puts("Web preset applies once, preserves saves, and handles retired game bits in menus and controls.");
}
