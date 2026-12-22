#include "../MiniConsole.ino"
#include <cassert>

static uint32_t now;

void event(Key key, bool held = false) {
  for (auto &button : buttons) button = Button{};
  if (key != KEY_COUNT) {
    buttons[key].held = held;
    buttons[key].pressed = true;
    buttons[key].heldAt = now;
  }
  clockNow = now;
  handleInput(now);
  now += 25;
}

void choose(int row, int col) {
  while (nameEditor.row != row) event(DOWN);
  if (row == nameEditor.ROWS) {
    if ((nameEditor.col >= 5) != (col >= 5)) event(RIGHT);
  } else {
    while (nameEditor.col != col) event(RIGHT);
  }
  event(A);
}

void pick(char key) {
  const char *found = strchr(nameEditor.KEYS, key);
  assert(found && *found);
  int index = found - nameEditor.KEYS;
  choose(index / nameEditor.COLS, index % nameEditor.COLS);
}

int main() {
  Preferences::flash.clear();
  setup();
  assert(!strcmp(consoleName, defaultConsoleName));
  assert(!prefs.getBytesLength(CONSOLE_NAME_KEY));
  event(B);
  event(A);
  assert(screen == SETTINGS);
  while (settingItem != consoleNameSettingItem()) event(DOWN);
  event(A);
  assert(screen == CONSOLE_NAME);
  render(now);

  choose(nameEditor.ROWS, 0);
  choose(nameEditor.ROWS, 9);
  assert(screen == CONSOLE_NAME && nameEditor.notice == ConsoleNameEditor::Empty);
  pick(' ');
  pick('N');
  pick('~');
  pick('E');
  pick('O');
  pick('-');
  pick('4');
  pick(' ');
  pick('Z');
  event(B, true);
  event(KEY_COUNT);
  assert(!strcmp(nameEditor.draft, " Neo-4 "));
  prefs.putBool("muted", true);
  Preferences::failNextWrite = true;
  choose(nameEditor.ROWS, 9);
  assert(screen == CONSOLE_NAME && nameEditor.notice == ConsoleNameEditor::SaveFailed);
  assert(!strcmp(consoleName, defaultConsoleName));
  choose(nameEditor.ROWS, 9);
  assert(screen == SETTINGS && settingItem == consoleNameSettingItem() && !strcmp(consoleName, "Neo-4"));
  assert(prefs.getBool("muted", false));

  event(A);
  assert(screen == CONSOLE_NAME && !strcmp(nameEditor.draft, "Neo-4"));
  for (int i = 0; i < 7; ++i) pick('Z');
  assert(nameEditor.length == 10 && nameEditor.notice == ConsoleNameEditor::Full);
  event(B, true);
  buttons[B].pressed = false;
  handleInput(now + 650);
  assert(screen == SETTINGS && !strcmp(consoleName, "Neo-4"));

  setup();
  assert(!strcmp(consoleName, "Neo-4"));
  openCrown();
  event(A);
  assert(!crownChoosing && !strcmp(crown.seats[0].name, "Neo-4"));
  uint8_t packet[PocketCrown::PACKET_SIZE];
  crown.write(packet);
  assert(!strcmp(reinterpret_cast<const char *>(packet + PocketCrown::ROSTER + 4), "Neo-4"));
  closeCrown();

  char bad[PocketCrown::NAME_SIZE];
  memset(bad, 'A', sizeof(bad));
  prefs.putBytes(CONSOLE_NAME_KEY, bad, sizeof(bad));
  setup();
  assert(!strcmp(consoleName, defaultConsoleName));
  puts("Console name: keyboard, bounds, cancel, failed save, reboot, default fallback, and wireless roster passed.");
}
