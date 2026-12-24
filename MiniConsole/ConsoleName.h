#pragma once
#include "ConsoleIdentity.h"

#ifdef MINICONSOLE_NAME_BYTES
constexpr char defaultConsoleName[ConsoleIdentity::NAME_SIZE] = {MINICONSOLE_NAME_BYTES};
#else
constexpr char defaultConsoleName[ConsoleIdentity::NAME_SIZE] = "Console";
#endif

constexpr char CONSOLE_NAME_KEY[] = "consoleName";
char consoleName[ConsoleIdentity::NAME_SIZE];
struct ConsoleNameEditor {
  static constexpr int COLS = 10, ROWS = 4;
  static constexpr char KEYS[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 -_~";
  enum Notice : uint8_t { Normal, Full, Empty, SaveFailed };
  char draft[ConsoleIdentity::NAME_SIZE]{};
  uint8_t length = 0, col = 0, row = 0;
  bool lower = false, backPending = false;
  Notice notice = Normal;

  char key(int row, int col) const {
    char letter = KEYS[row * COLS + col];
    return lower && letter >= 'A' && letter <= 'Z' ? letter + ('a' - 'A') : letter;
  }

  void clear() { length = 0; draft[0] = 0; }
  void erase() { if (length) draft[--length] = 0; }
  void type(char letter) {
    if (letter == '~') { lower = !lower; return; }
    if (length == sizeof(draft) - 1) { notice = Full; return; }
    draft[length++] = letter;
    draft[length] = 0;
  }
};
static_assert(sizeof(ConsoleNameEditor::KEYS) - 1 == ConsoleNameEditor::COLS * ConsoleNameEditor::ROWS,
              "The name keyboard must fill its grid");
ConsoleNameEditor nameEditor;

void loadConsoleName() {
  memcpy(consoleName, defaultConsoleName, sizeof(consoleName));
  char saved[sizeof(consoleName)];
  if (storageReady && prefs.getBytesLength(CONSOLE_NAME_KEY) == sizeof(saved) &&
      prefs.getBytes(CONSOLE_NAME_KEY, saved, sizeof(saved)) == sizeof(saved) &&
      saved[0] != ' ' && ConsoleIdentity::validName(saved)) {
    memcpy(consoleName, saved, sizeof(consoleName));
  }
}

void openConsoleName() {
  nameEditor = ConsoleNameEditor{};
  memcpy(nameEditor.draft, consoleName, sizeof(consoleName));
  nameEditor.length = strlen(consoleName);
  changeScreen(CONSOLE_NAME);
}

void handleConsoleName(uint32_t now) {
  auto &edit = nameEditor;
  if (buttons[B].pressed) edit.backPending = true;
  if (edit.backPending) {
    if (buttons[B].held) {
      if (now - buttons[B].heldAt >= 600) changeScreen(SETTINGS);
    } else {
      edit.erase();
      edit.notice = ConsoleNameEditor::Normal;
      edit.backPending = false;
    }
    return;
  }

  int dx = (buttons[RIGHT].pressed || buttons[RIGHT].repeated) - (buttons[LEFT].pressed || buttons[LEFT].repeated);
  int dy = (buttons[DOWN].pressed || buttons[DOWN].repeated) - (buttons[UP].pressed || buttons[UP].repeated);
  if (dx) {
    edit.col = edit.row == edit.ROWS ? (edit.col < edit.COLS / 2 ? 7 : 2) :
               (edit.col + edit.COLS + dx) % edit.COLS;
  }
  if (dy) {
    edit.row = (edit.row + edit.ROWS + 1 + dy) % (edit.ROWS + 1);
  }
  if (!buttons[A].pressed) return;
  edit.notice = ConsoleNameEditor::Normal;
  if (edit.row < edit.ROWS) {
    edit.type(edit.key(edit.row, edit.col));
    return;
  }
  if (edit.col < edit.COLS / 2) {
    edit.clear();
    return;
  }

  int first = 0, end = edit.length;
  while (first < end && edit.draft[first] == ' ') ++first;
  while (end > first && edit.draft[end - 1] == ' ') --end;
  if (first == end) { edit.notice = ConsoleNameEditor::Empty; return; }
  char name[sizeof(consoleName)]{};
  memcpy(name, edit.draft + first, end - first);
  if (strcmp(name, consoleName) &&
      (!storageReady || prefs.putBytes(CONSOLE_NAME_KEY, name, sizeof(name)) != sizeof(name))) {
    edit.notice = ConsoleNameEditor::SaveFailed;
    return;
  }
  memcpy(consoleName, name, sizeof(consoleName));
  changeScreen(SETTINGS);
}

template <typename Canvas>
void drawConsoleName(Canvas &c, uint16_t bg, uint16_t text, uint16_t selected) {
  const auto &edit = nameEditor;
  const int w = c.width(), h = c.height();
  const int cellW = (w - 8) / edit.COLS, cellH = h > 64 ? 17 : 8;
  const int left = (w - cellW * edit.COLS) / 2, top = h > 64 ? 22 : 12;
  c.setTextSize(1);
  c.setTextWrap(false);
  c.setTextColor(text);
  c.setCursor(4, 2);
  c.print("Name: ");
  c.print(edit.draft);
  for (int row = 0; row <= edit.ROWS; ++row) {
    bool actions = row == edit.ROWS;
    int width = actions ? cellW * edit.COLS / 2 : cellW;
    int columns = actions ? 2 : edit.COLS;
    int y = top + row * cellH;
    for (int col = 0; col < columns; ++col) {
      int x = left + col * width;
      bool active = edit.row == row && (actions ? edit.col / (edit.COLS / 2) : edit.col) == col;
      char entry[2] = {actions ? '\0' : edit.key(row, col), '\0'};
      const char *label = actions ? (col ? "Save" : "Clear") :
                          (entry[0] == ' ' ? "SP" : entry[0] == '~' ? "Aa" : entry);
      if (active) c.fillRect(x, y, width, cellH, selected);
      c.setTextColor(active ? bg : text);
      c.setCursor(x + (width - int(strlen(label)) * 6) / 2, y + (cellH - 8) / 2);
      c.print(label);
    }
  }
  const char *hint = h > 64 ? "A: SELECT   B: DELETE   HOLD B: CANCEL" : "B:Del / Hold:Back";
  if (edit.notice == ConsoleNameEditor::Full) hint = "10 character limit";
  if (edit.notice == ConsoleNameEditor::Empty) hint = "Enter a name";
  if (edit.notice == ConsoleNameEditor::SaveFailed) hint = "Save failed. Retry";
  c.setTextColor(text);
  c.setCursor((w - int(strlen(hint)) * 6) / 2, h - 8);
  c.print(hint);
}
