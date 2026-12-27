#pragma once
namespace SnesMenu {
bool render() {
  if (screen != SNES_MENU && screen != SNES_UPLOAD && screen != SNES_PAUSE) return false;
  using namespace TFTUI;
  usePalette(menuTheme);
  c().setRotation(flipped ? 2 : 0);
  c().fillScreen(BG);
  if (screen == SNES_UPLOAD) {
    TFTUI::heading("UPLOAD SNES ROM");
    small(11, 34, "JOIN THIS WI-FI NETWORK");
    text(11, 62, RomUpload::network(), TEXT, &FreeSansBold9pt7b);
    small(11, 71, "PASSWORD");
    text(11, 99, RomUpload::password());
    text(110, 99, "192.168.4.1", ACCENT, &FreeSansBold9pt7b);
    footer("B: CLOSE WI-FI");
  } else if (screen == SNES_PAUSE) {
    TFTUI::heading("SNES PAUSED");
    for (int i = pauseTop; i < pauseTop + 4 && i < PauseCount; ++i)
      row(44 + (i - pauseTop) * 22, PauseRows[i], i == 3 ? Mappings[mapping] : nullptr, i == pauseChoice);
    footer(pauseChoice == 3 ? "L/R: BUTTON MAP    B: RESUME" : "A: SELECT   RIGHT: QUICK   B: RESUME");
  } else {
    TFTUI::heading("SNES");
    if (SnesApp::cart.size) {
      text(11, 48, SnesApp::cart.title, TEXT, &FreeSansBold9pt7b);
      row(75, "Play", nullptr, selection == 0);
      row(102, "Upload ROM", nullptr, selection == 1);
    } else {
      text(11, 53, "No cartridge installed.");
      row(95, "Upload ROM", "Up to 2 MiB", true);
    }
    footer(SnesApp::error ? SnesApp::error : "A: SELECT    B: LIBRARY");
  }
  return true;
}
}
