#pragma once

namespace TFTLibrary {
enum Shelf : uint8_t { All, Favorites, Recent, Arcade, Multiplayer, Emulators, Tetris, Tools, ShelfCount };
constexpr const char *Titles[] = {"All games", "Favorites", "Recent", "Arcade", "Multiplayer", "Emulators", "Tetris", "Tools"};
constexpr uint8_t RecentCount = 5;
constexpr uint8_t EmptySlot = 31;
constexpr uint32_t EmptyRecent = 0x1ffffff;
constexpr Shelf HomeShelves[] = {Recent, Favorites, Arcade, Tetris, Tools};
constexpr uint8_t HomeCount = sizeof(HomeShelves) / sizeof(*HomeShelves);
Shelf shelf = ShelfCount;
uint8_t choice = 0;
bool atHome() { return shelf == ShelfCount; }
uint16_t starred = 0;
uint32_t played = EmptyRecent;
bool saveFailed = false;

// Persistent identities stay stable across builds with different game lists.
uint8_t slot(uint8_t game) {
  switch (game) {
    case SALVAGE: return 10;
    case PINE_DIVIDE: return 11;
    case SWITCHBACK: return 12;
    case PONG: return 15;
#ifdef MINICONSOLE_RAIL_GAMES
    case FUSE_YARD: return 9;
    case REDLINE_RELAY: return 14;
#endif
#ifdef MINICONSOLE_SNES
    case SNES: return 13;
#endif
    default: return game;
  }
}

bool favorite(uint8_t game) { return starred & (1u << slot(game)); }

bool isEmulator(uint8_t game) {
#if defined(MINICONSOLE_GAME_BOY) && defined(MINICONSOLE_SNES)
  return game == GAME_BOY || game == SNES;
#elif defined(MINICONSOLE_GAME_BOY)
  return game == GAME_BOY;
#elif defined(MINICONSOLE_SNES)
  return game == SNES;
#else
  (void)game;
  return false;
#endif
}

bool matches(uint8_t game, Shelf filter) {
  if (!gameVisible(game)) return false;
  switch (filter) {
    case All: return true;
    case Favorites: return favorite(game);
    case Arcade: return game != BLOCKS && game != PARTNERS && !isEmulator(game);
    case Tetris: return game == BLOCKS;
    case Multiplayer:
#ifdef MINICONSOLE_RAIL_GAMES
      if(game==FUSE_YARD)return true;
#endif
      return game == BLOCKS || game == PARTNERS || game == SALVAGE || game == SWITCHBACK || game == PONG;
    case Emulators: return isEmulator(game);
    default: return false;
  }
}

uint8_t list(Shelf filter, uint8_t (&games)[GAME_COUNT]) {
  uint8_t count = 0;
  if (filter != Recent) {
    for (uint8_t game = 0; game < GAME_COUNT; ++game)
      if (matches(game, filter)) games[count++] = game;
    return count;
  }
  uint16_t seen = 0;
  for (uint8_t i = 0; i < RecentCount; ++i) {
    const uint8_t id = (played >> (5 * i)) & 31;
    if (id >= 16 || (seen & (1u << id))) continue;
    for (uint8_t game = 0; game < GAME_COUNT; ++game) {
      if (slot(game) != id || !gameVisible(game)) continue;
      games[count++] = game;
      seen |= 1u << id;
      break;
    }
  }
  return count;
}

uint8_t currentIndex(const uint8_t *games, uint8_t count) {
  for (uint8_t i = 0; i < count; ++i)
    if (games[i] == menuItem) return i;
  return 0;
}

void load() {
  shelf = ShelfCount;
  choice = 0;
  starred = storageReady ? prefs.getUShort("favorites", 0) : 0;
  played = storageReady ? prefs.getUInt("recentGames2", UINT32_MAX) : EmptyRecent;
  if (played == UINT32_MAX) {
    const uint32_t old = prefs.getUInt("recentGames", 0xfffff);
    played = EmptyRecent;
    for (uint8_t i = 0; i < RecentCount; ++i) {
      const uint8_t id = (old >> (4 * i)) & 15;
      if (id < 15) played = (played & ~(31u << (5 * i))) | (uint32_t(id) << (5 * i));
    }
  }
  saveFailed = false;
  uint8_t games[GAME_COUNT];
  if (list(Recent, games)) menuItem = games[0];
}

void record(uint8_t game) {
  const uint8_t id = slot(game);
  if ((played & 31) == id) return;
  uint32_t updated = EmptyRecent;
  updated = (updated & ~31u) | id;
  uint16_t seen = 1u << id;
  uint8_t filled = 1;
  for (uint8_t i = 0; i < RecentCount && filled < RecentCount; ++i) {
    const uint8_t previous = (played >> (5 * i)) & 31;
    if (previous >= 16 || (seen & (1u << previous))) continue;
    updated = (updated & ~(31u << (5 * filled))) | (uint32_t(previous) << (5 * filled));
    seen |= 1u << previous;
    ++filled;
  }
  played = updated;
  saveFailed = !storageReady || prefs.putUInt("recentGames2", played) != sizeof(played);
}

void open();

void toggle(uint32_t now) {
  starred ^= 1u << slot(menuItem);
  saveFailed = !storageReady || prefs.putUShort("favorites", starred) != sizeof(starred);
  playSound(saveFailed ? Sound::Error : Sound::Confirm, now);
  if (shelf != Favorites || favorite(menuItem)) return;
  uint8_t games[GAME_COUNT];
  if (list(Favorites, games)) menuItem = games[0];
  else open();
}

void open() {
  shelf = ShelfCount;
  changeScreen(LIBRARY_CATALOG);
}

void catalog(uint32_t now) {
  if (buttons[B].pressed) { changeScreen(SYSTEM_MENU); return; }
  const int direction = int(buttons[DOWN].pressed) - int(buttons[UP].pressed);
  if (direction) {
    choice = (choice + HomeCount + direction) % HomeCount;
    playSound(Sound::Navigate, now);
  }
  if (buttons[A].pressed) menuAPending = true;
  if (!menuAPending) return;
  if (buttons[A].held) {
    if (now - buttons[A].heldAt >= OUT_HOLD_MS) {
      menuAPending = false;
      if (goingOut || saveGoingOut(true, drinkCount)) {
        shelf = All;
        changeScreen(DRINK_COUNTER);
      }
    }
    return;
  }
  menuAPending = false;
  uint8_t games[GAME_COUNT];
  const Shelf selectedShelf = HomeShelves[choice];
  if (selectedShelf == Tools) { ConsoleTools::open(LIBRARY_CATALOG); return; }
  const uint8_t count = list(selectedShelf, games);
  if (!count) { playSound(Sound::Error, now); return; }
  menuItem = games[0];
  shelf = selectedShelf;
  changeScreen(HOME);
}

void move(int direction, uint32_t now) {
  uint8_t games[GAME_COUNT];
  uint8_t count = list(shelf, games);
  if (!count) { shelf = All; count = list(shelf, games); }
  if (!count) return;
  const auto at = currentIndex(games, count);
  menuAPending = false;
  selectionAt = now;
  if (goingOut && ((direction < 0 && at == 0) || (direction > 0 && at + 1 == count))) {
    shelf = All;
    if (direction < 0) { partyItem = PARTY_COUNT - 1; changeScreen(PARTY_LIBRARY); }
    else changeScreen(DRINK_COUNTER);
    return;
  }
  menuItem = games[(at + count + direction) % count];
}
} // namespace TFTLibrary
