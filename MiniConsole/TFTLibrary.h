#pragma once

namespace TFTLibrary {
enum Shelf : uint8_t { All, Favorites, Recent, Arcade, Multiplayer, Emulators, ShelfCount };
constexpr const char *Titles[] = {"All games", "Favorites", "Recent", "Arcade", "Multiplayer", "Emulators"};
constexpr uint8_t RecentCount = 5;
constexpr uint8_t EmptySlot = 15;
constexpr uint32_t EmptyRecent = 0xfffff;
Shelf shelf = All, choice = All;
uint16_t starred = 0;
uint32_t played = EmptyRecent;
bool saveFailed = false;

// Persistent identities stay stable across builds with different game lists.
uint8_t slot(uint8_t game) {
  switch (game) {
    case SALVAGE: return 10;
    case PINE_DIVIDE: return 11;
    case SWITCHBACK: return 12;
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
    case Arcade: return game != PARTNERS && !isEmulator(game);
    case Multiplayer: return game == BLOCKS || game == PARTNERS || game == SALVAGE || game == SWITCHBACK;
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
    const uint8_t id = (played >> (4 * i)) & 15;
    if (id == EmptySlot || (seen & (1u << id))) continue;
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
  shelf = choice = All;
  starred = storageReady ? prefs.getUShort("favorites", 0) : 0;
  played = storageReady ? prefs.getUInt("recentGames", EmptyRecent) : EmptyRecent;
  saveFailed = false;
  uint8_t games[GAME_COUNT];
  if (list(Recent, games)) menuItem = games[0];
}

void record(uint8_t game) {
  const uint8_t id = slot(game);
  if ((played & 15) == id) return;
  uint32_t updated = EmptyRecent;
  updated = (updated & ~15u) | id;
  uint16_t seen = 1u << id;
  uint8_t filled = 1;
  for (uint8_t i = 0; i < RecentCount && filled < RecentCount; ++i) {
    const uint8_t previous = (played >> (4 * i)) & 15;
    if (previous == EmptySlot || (seen & (1u << previous))) continue;
    updated = (updated & ~(15u << (4 * filled))) | (uint32_t(previous) << (4 * filled));
    seen |= 1u << previous;
    ++filled;
  }
  played = updated;
  saveFailed = !storageReady || prefs.putUInt("recentGames", played) != sizeof(played);
}

void toggle(uint32_t now) {
  starred ^= 1u << slot(menuItem);
  saveFailed = !storageReady || prefs.putUShort("favorites", starred) != sizeof(starred);
  playSound(saveFailed ? Sound::Error : Sound::Confirm, now);
  if (shelf != Favorites || favorite(menuItem)) return;
  uint8_t games[GAME_COUNT];
  if (list(Favorites, games)) menuItem = games[0];
  else shelf = All;
}

void open() {
  choice = shelf;
  changeScreen(LIBRARY_CATALOG);
}

void catalog(uint32_t now) {
  if (buttons[B].pressed) { changeScreen(HOME); return; }
  const int direction = int(buttons[DOWN].pressed) - int(buttons[UP].pressed);
  if (direction) {
    choice = Shelf((choice + ShelfCount + direction) % ShelfCount);
    playSound(Sound::Navigate, now);
  }
  if (!buttons[A].pressed) return;
  uint8_t games[GAME_COUNT];
  const uint8_t count = list(choice, games);
  if (!count) { playSound(Sound::Error, now); return; }
  if (choice == Recent || choice == Favorites) menuItem = games[0];
  else menuItem = games[currentIndex(games, count)];
  shelf = choice;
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
