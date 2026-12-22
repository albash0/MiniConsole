#pragma once

uint8_t emulatorChoice = 0, emulatorPauseChoice = 0;
uint32_t emulatorChordAt = 0;
bool emulatorArmed = false;
constexpr const char *emulatorPauseRows[] = {"Resume", "Press Start", "Press Select", "Save & exit"};

bool handleEmulatorInput(uint32_t now) {
  if (screen == GB_MENU) {
    if (buttons[B].pressed) { playSound(Sound::Back, now); changeScreen(HOME); return true; }
    if (buttons[UP].pressed || buttons[DOWN].pressed) {
      if (EmulatorApp::cartridge().size) emulatorChoice ^= 1;
      playSound(Sound::Navigate, now);
    }
    if (buttons[A].pressed) {
      playSound(Sound::Confirm, now);
      if (emulatorChoice || !EmulatorApp::cartridge().size) {
        BattleRadio::stop();
        if (EmulatorApp::startUpload()) changeScreen(GB_UPLOAD);
      } else if (EmulatorApp::startGame()) {
        emulatorArmed = false;
        emulatorChordAt = 0;
        changeScreen(GB_PLAY);
      }
    }
    return true;
  }
  if (screen == GB_UPLOAD) {
    if (buttons[B].pressed) {
      playSound(Sound::Back, now);
      EmulatorApp::stopUpload();
      emulatorChoice = 0;
      changeScreen(GB_MENU);
    }
    return true;
  }
  if (screen == GB_PLAY || screen == GB_PAUSE) {
    if (!buttons[A].held && !buttons[B].held) emulatorArmed = true;
    if (!emulatorArmed) return true;
  }
  if (screen == GB_PLAY) {
    if (buttons[A].held && buttons[B].held) {
      if (!emulatorChordAt) emulatorChordAt = now;
      if (now - emulatorChordAt >= 550) {
        emulatorPauseChoice = 0;
        emulatorArmed = false;
        EmulatorApp::setButtons(0);
        changeScreen(GB_PAUSE);
        return true;
      }
    } else emulatorChordAt = 0;
    uint8_t keys = 0;
    if (buttons[A].held) keys |= GameBoyCore::A;
    if (buttons[B].held) keys |= GameBoyCore::B;
    if (buttons[UP].held) keys |= GameBoyCore::Up;
    if (buttons[DOWN].held) keys |= GameBoyCore::Down;
    if (buttons[LEFT].held) keys |= GameBoyCore::Left;
    if (buttons[RIGHT].held) keys |= GameBoyCore::Right;
    EmulatorApp::setButtons(keys);
    return true;
  }
  if (screen == GB_PAUSE) {
    constexpr int choices = sizeof(emulatorPauseRows) / sizeof(emulatorPauseRows[0]);
    if (buttons[UP].pressed || buttons[DOWN].pressed) {
      emulatorPauseChoice = (emulatorPauseChoice + (buttons[UP].pressed ? choices - 1 : 1)) % choices;
      playSound(Sound::Navigate, now);
    }
    if (buttons[B].pressed || buttons[A].pressed) {
      uint8_t choice = buttons[B].pressed ? 0 : emulatorPauseChoice;
      if (choice == 3) {
        if (EmulatorApp::leaveGame()) { changeScreen(GB_MENU); emulatorChoice = 0; }
      } else {
        EmulatorApp::resume(choice == 1 ? GameBoyCore::Start : choice == 2 ? GameBoyCore::Select : 0);
        emulatorArmed = false;
        emulatorChordAt = 0;
        changeScreen(GB_PLAY);
      }
    }
    return true;
  }
  return false;
}
