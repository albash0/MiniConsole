#pragma once

namespace CrownUI {
using namespace PocketCrown;

#ifdef MINICONSOLE_TFT114
inline auto &canvas() { return TFTUI::c(); }
constexpr uint16_t colors[PLAYERS] = {0xFAAC, 0x4E7F, 0x87EA, 0xC59F, 0xFE28};
#else
inline auto &canvas() { return oled; }
constexpr uint16_t colors[PLAYERS] = {WHITE, WHITE, WHITE, WHITE, WHITE};
#endif

void label(int x, int y, const char *s, uint16_t ink) {
  canvas().setCursor(x, y);
  canvas().setTextColor(ink);
  canvas().print(s);
}

void draw(uint32_t now) {
  auto &c = canvas();
#ifdef MINICONSOLE_TFT114
  TFTUI::usePalette(matchGameTheme && !crownChoosing ? menuTheme : UITheme::preset(0));
  const uint16_t bg = TFTUI::BG, fg = TFTUI::TEXT, dim = TFTUI::BORDER, gold = TFTUI::AMBER;
  c.setRotation(flipped ? 2 : 0);
  c.setFont(nullptr);
#else
  const uint16_t bg = BLACK, fg = WHITE, dim = WHITE, gold = WHITE;
#endif
  const int w = c.width(), h = c.height(), footerY = h - 9;
  c.setTextSize(1);
  c.setTextWrap(false);
  c.fillScreen(bg);
  char text[25];

  if (crownChoosing) {
    label(4, 3, "POCKET CROWN", gold);
    label(4, h / 5, consoleName, fg);
    label(4, h / 2 - 4, crownHost ? "[HOST]    JOIN" : " HOST    [JOIN]", fg);
    label(4, h - 21, crownRadioError ? "Radio failed" : "L/R: choose role", fg);
    label(4, footerY, "A:OPEN  B:BACK", fg);
    return;
  }
  if (crown.phase == Lobby || crown.phase == Countdown) {
    if (crown.room) snprintf(text, sizeof(text), "%04u  %u/5", unsigned(crown.room % 10000), crown.players());
    else snprintf(text, sizeof(text), "Looking for room");
    label(4, 2, text, gold);
    int spacing = (h - 22) / 5;
    for (int i = 0; i < PLAYERS; ++i) {
      const Seat &seat = crown.seats[i];
      const char marker = i == crown.local ? '>' : ' ';
      const char ready = crown.readyMask & (1 << i) ? '+' : ' ';
      snprintf(text, sizeof(text), "%c%d %c %s", marker, i + 1, ready, seat.token ? seat.name : "-");
      label(4, 12 + i * spacing, text, seat.token ? fg : dim);
    }
    if (crown.phase == Countdown) {
      snprintf(text, sizeof(text), "Starting in %u", (crown.countdown + 9) / 10);
      label(4, footerY, text, gold);
    } else {
      label(4, footerY, crown.local < PLAYERS ? (crown.localReady ? "A:WAIT  B:BACK" : "A:READY  B:BACK") : "B:BACK", fg);
    }
    return;
  }
  if (crown.phase == Closed || crown.leaving) {
    label(4, 3, "POCKET CROWN", gold);
    label(4, h / 2, "Room ended", fg);
    label(4, footerY, "B:LIBRARY", fg);
    return;
  }
  if (crown.phase == Finished) {
    snprintf(text, sizeof(text), "%s wins!", crown.seats[crown.arena.carrier].name);
    label(4, 2, text, gold);
    int spacing = (h - 22) / 5;
    for (int i = 0; i < PLAYERS; ++i) {
      snprintf(text, sizeof(text), "%-10s %2us", crown.seats[i].name,
               unsigned(crown.arena.runner[i].held * STEP_MS / 1000));
      label(4, 12 + i * spacing, text, fg);
    }
    label(4, footerY, "B:LIBRARY", fg);
    return;
  }

  const bool large = w > 128;
  const int x0 = 3, y0 = large ? 18 : 11, spanX = w - 7, spanY = h - y0 - (large ? 20 : 12);
  const int radius = large ? 5 : 3;
  const uint8_t carrier = crown.arena.carrier;
  if (carrier == NO_PLAYER) snprintf(text, sizeof(text), "Grab the crown!");
  else snprintf(text, sizeof(text), "%s  %u/15s", crown.seats[carrier].name,
                unsigned(crown.arena.runner[carrier].held * STEP_MS / 1000));
  label(4, 2, crown.stalled(now) ? "Waiting for link" : text, gold);
  c.drawRoundRect(x0, y0, spanX + 1, spanY + 1, radius, dim);
  if (carrier == NO_PLAYER) {
    const int x = w / 2, y = y0 + spanY / 2;
    c.drawTriangle(x - radius, y + 2, x + radius, y + 2, x, y - radius, gold);
  }
  for (int i = 0; i < PLAYERS; ++i) {
    const Runner &r = crown.arena.runner[i];
    int x = x0 + r.x * spanX / (UNIT * WIDTH);
    int y = y0 + r.y * spanY / (UNIT * HEIGHT);
    uint16_t ink = colors[i];
    c.fillCircle(x, y, radius, ink);
    if (i == carrier) c.drawCircle(x, y, radius + 2, gold);
    if (i == crown.local) c.drawFastHLine(x - 2, y - radius - 3, 5, fg);
    char digits[] = {char('1' + i), 0};
    if (large) label(x - 2, y - 3, digits, bg);
    int scoreX = 4 + i * (w - 6) / PLAYERS;
    snprintf(text, sizeof(text), "%d:%02u", i + 1, unsigned(r.held * STEP_MS / 1000));
    label(scoreX, footerY, text, i == crown.local ? fg : ink);
  }
}

#ifdef MINICONSOLE_TFT114
bool render(uint32_t now) {
  if (screen != CROWN_ROOM) return false;
  draw(now);
  return true;
}
#endif
}
