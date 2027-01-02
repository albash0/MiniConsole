#pragma once

namespace ConsoleTools {
constexpr const char *Labels[] = {"Console lights", "ESP Lights"};
uint8_t choice = 0;
Screen returnTo = SYSTEM_MENU;
void open(Screen parent) {
  returnTo = parent;
  choice = 0;
  changeScreen(TOOLS_SCREEN);
}

void handle(uint32_t now) {
  if (buttons[B].pressed) {
    changeScreen(returnTo);
    return;
  }
  if (buttons[UP].pressed || buttons[DOWN].pressed) {
    choice ^= 1;
    playSound(Sound::Navigate, now);
  }
  if (buttons[A].pressed) {
    if (choice == 0) ConsoleLight::open();
    else EspLightsApp::open();
  }
}
}
