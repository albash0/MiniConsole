#pragma once
#include <stddef.h>
#include <stdint.h>

namespace Cartridge {
constexpr size_t Limit = 512 * 1024;

struct Info {
  uint32_t magic, size, crc;
  char title[17];
};
Info readInfo();
const uint8_t *open(const Info &info);
void close();
const char *install(const uint8_t *data, size_t bytes);
void loadSave(uint32_t romCrc, uint8_t *data, size_t bytes);
bool storeSave(uint32_t romCrc, const uint8_t *data, size_t bytes);
constexpr size_t SaveLimit = 8 * 1024;
}
