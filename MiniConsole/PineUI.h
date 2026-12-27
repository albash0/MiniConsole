#pragma once

namespace PineUI {
using namespace PineDivide;

bool active() {
  return menuItem == PINE_DIVIDE &&
    (screen == NEW_READY || screen == NEW_PLAYING || screen == NEW_PAUSED || screen == NEW_OVER);
}

void landscape(Adafruit_GFX &c, int x, int y, int w, int h) {
  c.fillRoundRect(x, y, w, h, 3, 0x214D);
  c.fillCircle(x + w - 23, y + h / 3, 6, 0xFEC6);
  c.fillTriangle(x, y+h-4, x+w/3, y+4, x+w*2/3, y+h-4, 0x420C);
  c.fillTriangle(x+w/3, y+h-4, x+w*2/3, y+7, x+w-2, y+h-4, 0x2AEE);
  c.fillRect(x, y+h-8, w, 5, 0x8B65);
  for (int i = 0; i <= LegCount; ++i) {
    const int at = x+8+i*(w-16)/LegCount;
    c.drawFastVLine(at, y+h-6, 4, 0xFFE7);
  }
  const int position = screen == NEW_READY ? 5 : screen == NEW_OVER && pine.stage == Arrived ? w-20 :
    5 + int(pine.leg) * (w-26) / LegCount +
      ((pine.stage == OnTrail || pine.stage == Encounter) ?
        (pine.road().miles - pine.remaining) * (w-26) / (LegCount * pine.road().miles) : 0);
  const int wagonX = x+position, wagonY = y+h-12;
  c.fillRoundRect(wagonX, wagonY-7, 14, 9, 3, 0xFF5A);
  c.drawFastHLine(wagonX, wagonY+2, 15, 0x79C4);
  c.fillCircle(wagonX+3, wagonY+4, 2, 0x2908);
  c.fillCircle(wagonX+11, wagonY+4, 2, 0x2908);
}

void draw() {
#ifdef MINICONSOLE_TFT114
  constexpr bool wide = true;
  TFTUI::usePalette(matchGameTheme ? menuTheme : UITheme::preset(0));
  auto &c = TFTUI::c();
  c.setRotation(flipped ? 2 : 0);
  c.fillScreen(TFTUI::BG);
  TFTUI::heading("OREGON TRAIL");
  c.setFont(nullptr);
  const uint16_t fg = TFTUI::TEXT, accent = TFTUI::ACCENT, muted = TFTUI::MUTED;
  const uint16_t panel = TFTUI::PANEL, bg = TFTUI::BG, danger = TFTUI::AMBER;
#else
  constexpr bool wide = false;
  auto &c = oled;
  heading("OREGON TRAIL");
  const uint16_t fg = WHITE, accent = WHITE, muted = WHITE, panel = WHITE, bg = BLACK, danger = WHITE;
#endif
  c.setTextWrap(false);
  c.setTextSize(1);
  auto text = [&](int x, int y, const char *line, uint16_t color) {
    c.setTextColor(color);
    c.setCursor(x, y);
    c.print(line);
  };
  auto right = [&](int y, const char *line, uint16_t color) {
    text(c.width()-5-int(strlen(line))*6, y, line, color);
  };
  auto footer = [&](const char *line) {
    text((c.width()-int(strlen(line))*6)/2, wide ? 124 : 57, line, fg);
  };
  auto option = [&](int y, const char *name, const char *value, bool selected) {
    const uint16_t ink = selected && !wide ? bg : fg;
    if (selected) {
      c.fillRoundRect(4, y-2, c.width()-8, wide ? 13 : 10, 2, panel);
      if (wide) c.drawFastVLine(5, y-1, 10, accent);
    }
    text(9, y, name, ink);
    if (value) right(y, value, ink);
  };

  char line[44];
  if (screen == NEW_READY) {
    if (wide) landscape(c, 9, 33, 222, 34);
    text(7, wide ? 75 : 17, "Reach Alder Basin", accent);
    text(7, wide ? 91 : 29, "before the snow.", fg);
    text(7, wide ? 107 : 43, wide ? "Trade, hunt and care for your crew." : "Trade, hunt, survive.", muted);
    footer(wide ? "A: DEPART     B: LIBRARY" : "A:DEPART B:BACK");
    return;
  }
  snprintf(line, sizeof(line), wide ? "DAY %u OF %u" : "%u/%u", pine.day, pine.limit());
  right(wide ? 10 : 0, line, pine.day + 4 >= pine.limit() ? danger : muted);
  if (wide) landscape(c, 9, 31, 222, 26);
  snprintf(line, sizeof(line), wide ? "FOOD %u   REST %u   WAGON %u   KITS %u" : "F%u E%u W%u K%u",
    pine.food, pine.stamina, pine.wagon, pine.gear);
  text(7, wide ? 61 : 13, line, fg);

  if (screen == NEW_PAUSED || screen == NEW_OVER) {
    const bool paused = screen == NEW_PAUSED;
    const char *status = paused ? (pauseSaved ? "Camp saved" : "Save failed") : EndReasons[pine.ending];
    text(7, wide ? 85 : 28, status, paused ? (pauseSaved ? accent : danger) : pine.stage == Arrived ? accent : danger);
    snprintf(line, sizeof(line), "%u miles traveled", pine.miles);
    text(7, wide ? 103 : 43, line, muted);
    footer(paused ? (wide?"A: RESUME   RIGHT: QUICK   B: HOME":"A:RESUME B:HOME") : "A:RETRY B:HOME");
    return;
  }

  const int info = wide ? 75 : 24, first = wide ? 92 : 35, second = wide ? 107 : 46;
  if (pine.stage == Market) {
    snprintf(line, sizeof(line), "SUPPLY STOP / $%u", pine.money);
    text(7, info, line, accent);
    const uint8_t item = pineChoice;
    char price[12];
    snprintf(price, sizeof(price), "$%u", ShopPrices[item]);
    option(first, ShopNames[item], item == 4 ? nullptr : price, true);
    snprintf(line, sizeof(line), "Ammo %u / Medicine %u", pine.ammo, pine.medicine);
    text(9, second, line, pineUnavailable ? danger : muted);
    footer(pineUnavailable ? "CANNOT BUY" : wide ? "D-PAD: SELECT   A: BUY   B: PAUSE" : "A:BUY B:PAUSE");
    return;
  }
  if (pine.stage == River) {
    constexpr const char *methods[] = {"Wade across", "Hire a boat", "Rig a float"};
    constexpr const char *costs[] = {"Risk cargo / injury", "$14 / safe passage", "1 kit / gentle wear"};
    text(7, info, "RIVER CROSSING", accent);
    option(first, methods[pineChoice], "<  >", true);
    text(9, second, costs[pineChoice], pineUnavailable ? danger : muted);
    footer(pineUnavailable ? "NEED SUPPLIES" : "A:CROSS B:PAUSE");
    return;
  }
  if (pine.stage == Crew) {
    snprintf(line, sizeof(line), wide ? "TRAVELERS / %u MEDICINE" : "MEDICINE %u", pine.medicine);
    text(7, info, line, accent);
    char status[18];
    snprintf(status, sizeof(status), "%u / %s", pine.health[pineChoice], Conditions[pine.condition[pineChoice]]);
    option(first, CrewNames[pineChoice], status, true);
    text(9, second, "Dose heals 25 HP", pineUnavailable ? danger : muted);
    footer(wide ? "D-PAD: TRAVELER  A: TREAT  B: BACK" : "A:TREAT B:BACK");
    return;
  }
  if (pine.stage == Hunting) {
    snprintf(line, sizeof(line), wide ? "HUNT / AMMO %u / FOOD +%u" : "AMMO %u / FOOD +%u", pine.ammo, pine.huntFood);
    text(7, info, line, accent);
    const int left = 12, width = c.width() - 24;
    const int y = first + 4;
    c.drawFastHLine(left, y, width, muted);
    const int targetX = left + pine.huntTarget * width / 100;
    c.fillRoundRect(targetX - 4, y - 4, 9, 9, 2, accent);
    const int cursor = left + PineController::huntPosition(millis()) * width / 100;
    c.drawFastVLine(cursor, y - 7, 15, fg);
    snprintf(line, sizeof(line), "%u shots in this hunt", pine.huntShots);
    text(9, second, line, muted);
    footer("A:SHOOT B:BACK");
    return;
  }
  if (pine.stage == Fork) {
    const auto &routes = Legs[pine.leg].routes;
    const auto &chosen = routes[pineChoice];
    if (wide) {
      snprintf(line, sizeof(line), "%s / %s", Legs[pine.leg].name, chosen.exposed ? "exposed route" : "sheltered route");
      text(7, info, line, accent);
    } else {
      snprintf(line, sizeof(line), "Wear %u  Forage %u", chosen.grade, chosen.forage);
      text(7, info, line, accent);
    }
    for (int i = 0; i < 2; ++i) {
      const auto &route = routes[i];
      if (wide) snprintf(line, sizeof(line), "%u mi / wear %u / forage %u", route.miles, route.grade, route.forage);
      else snprintf(line, sizeof(line), "%u mi", route.miles);
      option(i == 0 ? first : second, route.name, line, pineChoice == i);
    }
  } else if (pine.stage == Encounter) {
    const auto &event = Scenes[pine.event];
    text(7, info, wide ? event.title : event.choices[pineChoice].detail, accent);
    if (wide) text(7, info + 8, event.caption, muted);
    for (int i = 0; i < 2; ++i) {
      option(i == 0 ? first : second, event.choices[i].name,
        wide ? event.choices[i].detail : nullptr, pineChoice == i);
    }
  } else {
    snprintf(line, sizeof(line), "%s / %u mi left", WeatherNames[pine.weather], pine.remaining);
    text(7, info, line, accent);
    if (wide) right(info, pine.road().name, muted);
    option(first, ActionNames[pineChoice], "<  >", true);
    const auto action = Action(pineChoice);
    if (action == Travel || action == Push) {
      const bool pushing = action == Push;
      if (wide) snprintf(line, sizeof(line), "%u mi / F-%u  E-%u  W-%u",
        pine.distance(pushing), pine.foodCost(pushing), pine.fatigue(pushing), pine.wear(pushing));
      else snprintf(line, sizeof(line), "%u mi F-%u E-%u", pine.distance(pushing),
        pine.foodCost(pushing), pine.fatigue(pushing));
    }
    else if (action == Camp) snprintf(line, sizeof(line), "Rest +28 / food -%u", pine.foodCost());
    else if (action == Hunt) snprintf(line, sizeof(line), "3 timed shots / ammo %u", pine.ammo);
    else if (action == CheckCrew) snprintf(line, sizeof(line), "%u alive / %u medicine", pine.survivors(), pine.medicine);
    else if (action == Rationing) snprintf(line, sizeof(line), "%s / food -%u per day", RationNames[pine.rations], pine.foodCost());
    else if (action == Repair) snprintf(line, sizeof(line), pine.wagon == 100 ? "Wagon is sound" : !pine.gear ? "No spare kits" : "Wagon +36 / kit -1");
    else snprintf(line, sizeof(line), pine.forageLeft ? "Forage patches: %u" : "No forage here", pine.forageLeft);
    text(9, second, line, pineUnavailable ? danger : muted);
  }
  footer(pineUnavailable && pine.stage == Encounter ? "NEED SUPPLIES" :
    wide ? "D-PAD: SELECT   A: CHOOSE   B: PAUSE" : "A:CHOOSE B:PAUSE");
}

#ifdef MINICONSOLE_TFT114
bool render() {
  if (!active()) return false;
  draw();
  return true;
}
#endif
}
