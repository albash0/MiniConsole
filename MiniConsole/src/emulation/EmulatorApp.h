#pragma once
#include "Cartridge.h"
#include "GameBoyCore.h"

namespace EmulatorApp {
void refresh();
const Cartridge::Info &cartridge();
const char *message();
bool startGame();
void setButtons(uint8_t buttons);
bool update(uint32_t now, bool flipped);
bool active();
uint16_t *pixels();
bool clearPillars();
void resume(uint8_t virtualButton = 0);
bool leaveGame();
bool startUpload();
void stopUpload();
const char *network();
const char *password();
void status();
}
