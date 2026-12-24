#pragma once
namespace SnesMenu {
uint8_t selection = 0, pauseChoice = 0, pauseTop = 0;
uint8_t mapping = 0;
uint32_t chordAt = 0;
bool armed = false;
constexpr const char *PauseRows[] = {"Resume", "Press Start", "Press Select", "Buttons", "Exit"};
constexpr const char *Mappings[] = {"A / B", "Y / B", "X / A", "L / R"};
constexpr uint16_t First[] = {SnesApp::A, SnesApp::Y, SnesApp::X, SnesApp::L};
constexpr uint16_t Second[] = {SnesApp::B, SnesApp::B, SnesApp::A, SnesApp::R};
constexpr int PauseCount = sizeof(PauseRows) / sizeof(*PauseRows);

void open() {
  SnesApp::refresh();
  selection = 0;
  changeScreen(SNES_MENU);
}
void resume(uint16_t pulse) {
  armed = false; chordAt = 0;
  SnesApp::resume(pulse);
  changeScreen(SNES_PLAY);
}
bool handle(uint32_t now) {
  if (screen == SNES_MENU) {
#ifdef MINICONSOLE_USB_BENCH
    if (snesProbeRequested) {
      snesProbeRequested = false;
      if (SnesApp::startProbe()) resume(0);
      return true;
    }
#endif
    if (buttons[B].pressed) changeScreen(HOME);
    else if (SnesApp::cart.size && (buttons[UP].pressed || buttons[DOWN].pressed)) selection ^= 1;
    else if (buttons[A].pressed) {
      if (selection || !SnesApp::cart.size) {
        BattleRadio::stop();
        if (RomUpload::start(true)) changeScreen(SNES_UPLOAD);
        else SnesApp::error = "Could not start Wi-Fi.";
      } else if (SnesApp::start()) resume(0);
    }
    return true;
  }
  if (screen == SNES_UPLOAD) {
    if (buttons[B].pressed) { RomUpload::stop(); open(); }
    return true;
  }
  if (screen != SNES_PAUSE && screen != SNES_PLAY) return false;
  if (!buttons[A].held && !buttons[B].held) armed = true;
  if (!armed) return true;
  if (screen == SNES_PLAY) {
    uint16_t keys = 0;
    if (buttons[A].held && buttons[B].held) {
      if (!chordAt) chordAt = now;
      if (now - chordAt >= 550) {
        pauseChoice = pauseTop = 0; armed = false;
        SnesApp::setButtons(0);
        changeScreen(SNES_PAUSE);
        return true;
      }
    } else {
      chordAt = 0;
      if (buttons[A].held) keys |= First[mapping];
      if (buttons[B].held) keys |= Second[mapping];
    }
    if (buttons[UP].held) keys |= SnesApp::Up;
    if (buttons[DOWN].held) keys |= SnesApp::Down;
    if (buttons[LEFT].held) keys |= SnesApp::Left;
    if (buttons[RIGHT].held) keys |= SnesApp::Right;
    SnesApp::setButtons(keys);
    return true;
  }
  if (buttons[UP].pressed || buttons[DOWN].pressed) {
    pauseChoice = (pauseChoice + (buttons[UP].pressed ? PauseCount - 1 : 1)) % PauseCount;
    if (pauseChoice < pauseTop) pauseTop = pauseChoice;
    if (pauseChoice > pauseTop + 3) pauseTop = pauseChoice - 3;
  }
  if (pauseChoice == 3 && (buttons[LEFT].pressed || buttons[RIGHT].pressed))
    mapping = (mapping + (buttons[LEFT].pressed ? 3 : 1)) % 4;
  if (buttons[B].pressed) resume(0);
  else if (buttons[A].pressed) {
    if (pauseChoice == 4) { SnesApp::stop(); open(); }
    else if (pauseChoice == 3) mapping = (mapping + 1) % 4;
    else resume(pauseChoice == 1 ? SnesApp::Start : pauseChoice == 2 ? SnesApp::Select : 0);
  }
  return true;
}
}
