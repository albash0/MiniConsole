#pragma once

bool renderEmulator() {
  if (screen != GB_MENU && screen != GB_UPLOAD && screen != GB_PAUSE) return false;
  using namespace TFTUI;
  usePalette(menuTheme);
  c().setRotation(flipped ? 2 : 0);
  c().fillScreen(BG);
  if (screen == GB_UPLOAD) {
    TFTUI::heading("UPLOAD ROM");
    small(11, 34, "JOIN THIS WI-FI NETWORK");
    text(11, 62, EmulatorApp::network(), TEXT, &FreeSansBold9pt7b);
    small(11, 71, "PASSWORD");
    text(11, 99, EmulatorApp::password());
    text(110, 99, "192.168.4.1", ACCENT, &FreeSansBold9pt7b);
    footer("B: CLOSE WIFI");
  } else if (screen == GB_PAUSE) {
    TFTUI::heading("GAME BOY PAUSED");
    for (int i = 0; i < 4; ++i) row(46 + i * 19, emulatorPauseRows[i], nullptr, emulatorPauseChoice == i);
    footer(EmulatorApp::message() ? EmulatorApp::message() : "A: SELECT   RIGHT: QUICK   B: RESUME");
  } else {
    TFTUI::heading("GAME BOY");
    const auto &cart = EmulatorApp::cartridge();
    if (cart.size) {
      text(11, 48, cart.title, TEXT, &FreeSansBold9pt7b);
      row(75, "Play", nullptr, emulatorChoice == 0);
      row(102, "Upload ROM", nullptr, emulatorChoice == 1);
    } else {
      text(11, 53, "No cartridge installed.");
      row(95, "Upload ROM", nullptr, true);
    }
    footer(EmulatorApp::message() ? EmulatorApp::message() : "A: SELECT        B: LIBRARY");
  }
  return true;
}
