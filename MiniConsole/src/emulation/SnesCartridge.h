#pragma once
#include "Cartridge.h"

namespace SnesCartridge {
constexpr size_t Limit = 2 * 1024 * 1024;
constexpr size_t HeaderSample = 64 * 1024;
Cartridge::Info readInfo();
const uint8_t *open(const Cartridge::Info &info, bool &hirom);
void close();
using Reader = int (*)(void *, uint8_t *, size_t);
const char *install(size_t bytes, Reader read, void *context);
}
