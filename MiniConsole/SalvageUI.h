#pragma once

namespace SalvageUI {
using namespace SalvageDive;

const char *cardName(uint8_t card, char (&number)[4]) {
  constexpr const char *specials[] = {"Sonar Ping", "Cut Cable", "Hot Coil", "Cargo Link"};
  if (isTag(card)) { snprintf(number, sizeof(number), "%u", card); return number; }
  return card >= SonarPing && card <= CargoLink ? specials[card - SonarPing] : "-";
}

const char *playerName(uint8_t player, char (&label)[12]) {
  if(SalvageApp::wireless)return SalvageApp::network.playerName(player);
  snprintf(label, sizeof(label), "Player %u", player + 1);
  return label;
}

void draw() {
  const Game &game = SalvageApp::game;
#ifdef MINICONSOLE_TFT114
  TFTUI::usePalette(matchGameTheme ? menuTheme : UITheme::preset(0));
  auto &c = TFTUI::c();
  c.setRotation(flipped ? 2 : 0);
  c.fillScreen(TFTUI::BG);
  TFTUI::heading("FLIP 7");
  c.setFont(nullptr);
  const uint16_t fg = TFTUI::TEXT, muted = TFTUI::MUTED, accent = TFTUI::ACCENT, bg = TFTUI::BG;
  constexpr bool large = true;
#else
  auto &c = oled;
  heading("FLIP 7");
  const uint16_t fg = WHITE, muted = WHITE, accent = WHITE, bg = BLACK;
  constexpr bool large = false;
#endif
  const int w = c.width();
  c.setTextSize(1);
  c.setTextWrap(false);
  auto label = [&](int x, int y, const char *text, uint16_t color) {
#ifdef MINICONSOLE_TFT114
    c.setFont(nullptr);
#endif
    c.setCursor(x, y);
    c.setTextColor(color);
    c.print(text);
  };
  auto right = [&](int y, const char *text, uint16_t color) { label(w - 4 - int(strlen(text)) * 6, y, text, color); };
  auto footer = [&](const char *text) {
#ifdef MINICONSOLE_TFT114
    TFTUI::footer(text);
#else
    label((w - int(strlen(text)) * 6) / 2, 57, text, fg);
#endif
  };

  char line[36];
  if (SalvageApp::choosing) {
    char players[4];snprintf(players,sizeof(players),"%u",SalvageApp::playerCount());
    const bool wifi=SalvageApp::wireless;
#ifdef MINICONSOLE_TFT114
    TFTUI::row(48,"Play",wifi?"ESP-NOW":"Local",SalvageApp::row==0);
    TFTUI::row(79,wifi?"Role":"Players",wifi?(SalvageApp::hosting?"Host":"Join"):players,SalvageApp::row==1);
#else
    drawRow(19,"Play",SalvageApp::row==0,wifi?"ESP-NOW":"Local");
    drawRow(35,wifi?"Role":"Players",SalvageApp::row==1,wifi?(SalvageApp::hosting?"Host":"Join"):players);
#endif
    if(SalvageApp::radioError)label(5,large?103:46,"Radio failed. Try again.",accent);
    footer(large?"UP/DOWN: SELECT  L/R: SET  A: OPEN":"U/D:ROW L/R:SET A:GO");
    return;
  }

  if(SalvageApp::wireless){
    const auto &link=SalvageApp::network.link;
    if(link.leaving||link.phase==ConsoleRoom::Closed){
      label(5,large?58:26,link.leaving?"Leaving room...":"Room ended",accent);
      footer("B: LIBRARY");return;
    }
    if(link.phase==ConsoleRoom::Lobby||link.phase==ConsoleRoom::Countdown){
      if(link.room)snprintf(line,sizeof(line),"ROOM %04u / %u players",unsigned(link.room%10000),link.players());
      else snprintf(line,sizeof(line),"Looking for a host...");
      label(5,large?29:12,line,accent);
      for(uint8_t i=0;i<ConsoleRoom::PLAYERS;++i){
        const auto &seat=link.seats[i];
        snprintf(line,sizeof(line),"%c %c %-10s",i==link.local?'>':' ',link.ready&(1<<i)?'+':' ',seat.token?seat.name:"-");
        label(large?18:4,(large?46:21)+i*(large?13:7),line,seat.token?fg:muted);
      }
      if(link.phase==ConsoleRoom::Countdown){snprintf(line,sizeof(line),"Starting in %u",(link.countdown+9)/10);footer(line);}
      else footer(link.host?"A: START WHEN READY  B: BACK":link.local<ConsoleRoom::PLAYERS?(link.localReady?"A: NOT READY  B: BACK":"A: READY  B: BACK"):"JOINING... B: BACK");
      return;
    }
    if(link.stalled(millis())){
      label(5,large?54:24,"Reconnecting...",accent);
      label(5,large?77:38,"Game is paused",fg);
      footer("HOLD B: EXIT");return;
    }
  }

  if (game.phase == Phase::Results) {
    const uint8_t winners = game.winners();
    label(5, large ? 30 : 12, (winners & (winners - 1)) ? "Final scores / Tie" : "Final scores", accent);
    for (uint8_t i = 0; i < game.players; ++i) {
      char player[12];
      snprintf(line, sizeof(line), "%c %-10s  %u", winners & (1 << i) ? '*' : ' ', playerName(i, player), game.scores[i]);
      label(5, (large ? 45 : 21) + i * (large ? 14 : 7), line, fg);
    }
    footer(SalvageApp::wireless?(SalvageApp::network.link.host?"A: NEW GAME  HOLD B: EXIT":"WAIT FOR HOST  HOLD B: EXIT"):"A: NEW GAME   B: BACK");
    return;
  }

  if (large) {
    char player[12];
    snprintf(line, sizeof(line), "%s / R%u", playerName(game.player, player), game.dive);
  } else {
    snprintf(line, sizeof(line), "%s%u R%u", "P", game.player + 1, game.dive);
  }
  right(large ? 10 : 0, line, muted);
  if (game.phase == Phase::Handoff) {
    char player[12];
    snprintf(line, sizeof(line), "%s's turn", playerName(game.player, player));
    label(6, large ? 48 : 20, line, accent);
    snprintf(line, sizeof(line), "Total %u", game.scores[game.player]);
    label(6, large ? 69 : 36, line, fg);
    footer("A: READY    B: BACK");
    return;
  }
  if (game.phase == Phase::Release) {
    label(6, large ? 45 : 18, "Cut Cable", accent);
    snprintf(line, sizeof(line), "Release number %u?", SalvageApp::releaseTag);
    label(6, large ? 70 : 32, line, fg);
    label(6, large ? 96 : 44, "Keep its points.", muted);
    footer(SalvageApp::ownTurn()?(large ? "L/R: PICK   A: RELEASE   B: KEEP ALL" : "L/R:PICK A:YES B:KEEP"):"WAIT FOR THEIR CHOICE");
    return;
  }
  if (game.phase == Phase::Banked || game.phase == Phase::Bust) {
    if (game.phase == Phase::Bust) snprintf(line, sizeof(line), "Bust! Duplicate %u", game.lastCard);
    else if (game.bonusBanked) snprintf(line, sizeof(line), "Banked %u (+%u)", game.pot, bonus(game.target));
    else snprintf(line, sizeof(line), "Banked %u", game.pot);
    label(6, large ? 48 : 21, line, accent);
    snprintf(line, sizeof(line), "Total %u", game.scores[game.player]);
    label(6, large ? 73 : 36, line, fg);
    footer(SalvageApp::wireless?(SalvageApp::ownTurn()?"A: NEXT  HOLD B: EXIT":"WAIT FOR NEXT  HOLD B: EXIT"):"A: NEXT    B: BACK");
    return;
  }

  snprintf(line, sizeof(line), "ROUND %u  TOTAL %u", game.pot, game.scores[game.player]);
  label(large ? 9 : 4, large ? 36 : 13, line, fg);
  if (large) {
    constexpr uint16_t paper = 0xFF9A, ink = 0x216A, shadow = 0x0824;
    constexpr uint16_t colors[] = {0xD9C8,0xAB06,0x0BAA,0x21D7,0x70F3,0xC284,0x0533,0xA98E,0x4BE7,0xB3C4};
    const uint8_t count = game.unique();
    const int gap = count > 1 ? (196 / (count - 1) < 42 ? 196 / (count - 1) : 42) : 0;
    const int left = (w - (38 + (count ? count - 1 : 0) * gap)) / 2;
    uint8_t card = 0;
    for (uint8_t tag = 1; tag <= TAGS; ++tag) {
      if (!(game.tags & tagBit(tag))) continue;
      const int x = left + card++ * gap, y = 45, width = 38, height = 51;
      const uint16_t trim = colors[tag - 1];
      c.fillRoundRect(x + 2, y + 2, width, height, 4, shadow);
      c.fillRoundRect(x, y, width, height, 4, paper);
      c.drawRoundRect(x, y, width, height, 4, trim);
      c.fillRoundRect(x + 3, y + 3, width - 6, 12, 2, trim);
      snprintf(line, sizeof(line), "%u", tag);
      label(x + 6, y + 5, line, paper);
      if (gap >= 38 || card == count) {
        c.setTextSize(2);
        c.setCursor(x + (width - int(strlen(line)) * 12) / 2, y + 23);
        c.setTextColor(ink);
        c.print(line);
        c.setTextSize(1);
        c.fillCircle(x + width / 2, y + height - 6, 2, trim);
      }
    }
  } else {
    const int slot = (w - 8) / TAGS;
    uint8_t index = 0;
    for (uint8_t tag = 1; tag <= TAGS; ++tag) {
      if (!(game.tags & tagBit(tag))) continue;
      const int x = 4 + index++ * slot;
      c.fillRoundRect(x, 25, slot - 1, 13, 2, fg);
      snprintf(line, sizeof(line), "%u", tag);
      label(x + (slot - int(strlen(line)) * 6) / 2, 28, line, bg);
    }
  }
  if (isTag(game.lastCard)) snprintf(line, sizeof(line), "Number %u", game.lastCard);
  else if (game.lastCard == CutCable && game.cutTag) snprintf(line, sizeof(line), "Released %u", game.cutTag);
  else if (game.lastCard == CargoLink) snprintf(line, sizeof(line), "Cargo Link +%u", game.lastGain);
  else if (game.lastCard != None) {
    char number[4];
    snprintf(line, sizeof(line), "%s", cardName(game.lastCard, number));
  } else line[0] = 0;
  if (game.peek()) {
    char number[4];
    snprintf(line, sizeof(line), "Sonar: %s", cardName(game.peek(), number));
  } else if (game.coil) snprintf(line, sizeof(line), "Hot Coil / next odd x2");
  label(large ? 9 : 4, large ? 106 : 44, line, accent);
  footer(SalvageApp::ownTurn()?(SalvageApp::wireless&&SalvageApp::network.pending?"SENDING... HOLD B: EXIT":large ? "A: HIT    B: STAY    HOLD B: EXIT" : "A:HIT   B:STAY"):"THEIR TURN / HOLD B: EXIT");
}

#ifdef MINICONSOLE_TFT114
bool render() {
  if (screen != SALVAGE_SCREEN) return false;
  draw();
  return true;
}
#endif
}
