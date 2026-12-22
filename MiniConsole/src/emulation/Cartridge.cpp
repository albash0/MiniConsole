#ifdef MINICONSOLE_TFT114
#include "Cartridge.h"
#include <Preferences.h>
#include <esp_partition.h>
#include <esp_rom_crc.h>
#include <string.h>

namespace Cartridge {
namespace {
constexpr uint32_t RomMagic = 0x47425231, SaveMagic = 0x47425331;
constexpr size_t Sector = 4096, SaveBank = 12 * 1024;
struct SaveHeader { uint32_t magic, romCrc, bytes, serial, dataCrc; };
esp_partition_mmap_handle_t mapping;
bool mapped = false;

const esp_partition_t *partition(const char *name) {
  return esp_partition_find_first(ESP_PARTITION_TYPE_DATA, ESP_PARTITION_SUBTYPE_ANY, name);
}
uint32_t crc(const uint8_t *data, size_t bytes) { return esp_rom_crc32_le(0, data, bytes); }
bool writeBytes(const esp_partition_t *part, size_t offset, const uint8_t *data, size_t bytes) {
  uint8_t chunk[1024];
  while (bytes) {
    size_t count = bytes < sizeof(chunk) ? bytes : sizeof(chunk);
    memcpy(chunk, data, count);
    if (esp_partition_write(part, offset, chunk, count) != ESP_OK) return false;
    offset += count;
    data += count;
    bytes -= count;
  }
  return true;
}
bool validInfo(const Info &info) {
  return info.magic == RomMagic && info.size >= 32768 && info.size <= Limit &&
         !(info.size & (info.size - 1)) && info.title[16] == 0;
}
bool readSaveHeader(const esp_partition_t *part, int bank, SaveHeader &header) {
  return esp_partition_read(part, bank * SaveBank, &header, sizeof(header)) == ESP_OK &&
    header.magic == SaveMagic && header.bytes && header.bytes <= SaveLimit;
}
bool completeSave(const esp_partition_t *part, int bank, const SaveHeader &header) {
  uint8_t chunk[512];
  uint32_t sum = 0;
  size_t start = bank * SaveBank + sizeof(header);
  for (size_t at = 0; at < header.bytes; at += sizeof(chunk)) {
    size_t bytes = header.bytes - at;
    if (bytes > sizeof(chunk)) bytes = sizeof(chunk);
    if (esp_partition_read(part, start + at, chunk, bytes) != ESP_OK) return false;
    sum = esp_rom_crc32_le(sum, chunk, bytes);
  }
  return sum == header.dataCrc;
}
bool readSave(const esp_partition_t *part, int bank, uint32_t romCrc, uint8_t *data,
              size_t bytes, uint32_t &serial) {
  SaveHeader header{};
  if (!readSaveHeader(part, bank, header) || header.romCrc != romCrc || header.bytes != bytes) return false;
  if (esp_partition_read(part, bank * SaveBank + sizeof(header), data, bytes) != ESP_OK ||
      crc(data, bytes) != header.dataCrc) return false;
  serial = header.serial;
  return true;
}
bool newer(uint32_t a, uint32_t b) { return int32_t(a - b) > 0; }
}

Info readInfo() {
  Preferences preferences;
  Info info{};
  if (preferences.begin("emulator", true) && preferences.getBytesLength("rom") == sizeof(info))
    preferences.getBytes("rom", &info, sizeof(info));
  return validInfo(info) ? info : Info{};
}

const uint8_t *open(const Info &info) {
  close();
  const esp_partition_t *part = partition("rom");
  if (!part || !validInfo(info) || info.size > part->size) return nullptr;
  const void *data = nullptr;
  if (esp_partition_mmap(part, 0, info.size, ESP_PARTITION_MMAP_DATA, &data, &mapping) != ESP_OK)
    return nullptr;
  mapped = true;
  auto *rom = static_cast<const uint8_t *>(data);
  if (crc(rom, info.size) == info.crc) return rom;
  close();
  return nullptr;
}

void close() {
  if (mapped) esp_partition_munmap(mapping);
  mapped = false;
}

const char *install(const uint8_t *data, size_t bytes) {
  if (bytes < 32768 || bytes > Limit || data[0x148] > 4 ||
      bytes != (size_t(32768) << data[0x148])) return "ROM size does not match its Game Boy header.";
  uint8_t checksum = 0;
  for (size_t i = 0x134; i <= 0x14c; ++i) checksum -= data[i] + 1;
  if (checksum != data[0x14d]) return "This file has an invalid Game Boy header.";
  switch (data[0x147]) {
    case 0x00: case 0x01: case 0x02: case 0x03: case 0x05: case 0x06:
    case 0x0f: case 0x10: case 0x11: case 0x12: case 0x13:
    case 0x19: case 0x1a: case 0x1b: case 0x1c: case 0x1d: case 0x1e: break;
    default: return "This cartridge controller is unsupported.";
  }
  if (data[0x149] > 5) return "This cartridge RAM type is unsupported.";

  const esp_partition_t *part = partition("rom");
  if (!part || bytes > part->size) return "ROM storage is unavailable.";
  Preferences preferences;
  if (!preferences.begin("emulator", false)) return "ROM metadata is unavailable.";
  Info info{RomMagic, uint32_t(bytes), crc(data, bytes), {}};
  size_t length = (data[0x143] & 0x80) ? 11 : 16;
  for (size_t i = 0; i < length && data[0x134 + i]; ++i) {
    unsigned char c = data[0x134 + i];
    info.title[i] = c >= 32 && c <= 126 ? c : '?';
  }
  if (!info.title[0]) strcpy(info.title, "Untitled ROM");
  const size_t eraseBytes = (bytes + Sector - 1) & ~(Sector - 1);
  if (esp_partition_erase_range(part, 0, eraseBytes) != ESP_OK ||
      !writeBytes(part, 0, data, bytes) ||
      preferences.putBytes("rom", &info, sizeof(info)) != sizeof(info))
    return "Flash write failed. Upload the ROM again.";
  return nullptr;
}

void loadSave(uint32_t romCrc, uint8_t *data, size_t bytes) {
  if (!data || !bytes || bytes > SaveLimit) return;
  const auto *part = partition("romsave");
  if (!part) return;
  SaveHeader a{}, b{};
  bool first = readSaveHeader(part, 0, a) && a.romCrc == romCrc && a.bytes == bytes;
  bool second = readSaveHeader(part, 1, b) && b.romCrc == romCrc && b.bytes == bytes;
  if (!first && !second) return;
  int preferred = second && (!first || newer(b.serial, a.serial)) ? 1 : 0;
  uint32_t serial;
  if (!readSave(part, preferred, romCrc, data, bytes, serial) &&
      !readSave(part, 1 - preferred, romCrc, data, bytes, serial))
    memset(data, 0xff, bytes);
}

bool storeSave(uint32_t romCrc, const uint8_t *data, size_t bytes) {
  const auto *part = partition("romsave");
  if (!part || !data || !bytes || bytes > SaveLimit || part->size < 2 * SaveBank) return false;
  SaveHeader a{}, b{};
  bool validA = readSaveHeader(part, 0, a) && completeSave(part, 0, a);
  bool validB = readSaveHeader(part, 1, b) && completeSave(part, 1, b);
  bool matchingA = validA && a.romCrc == romCrc && a.bytes == bytes;
  bool matchingB = validB && b.romCrc == romCrc && b.bytes == bytes;
  int bank;
  if (matchingA && matchingB) bank = newer(b.serial, a.serial) ? 0 : 1;
  else if (matchingA || matchingB) bank = matchingA ? 1 : 0;
  else bank = !validA || (validB && newer(b.serial, a.serial)) ? 0 : 1;
  uint32_t serial = validA && (!validB || newer(a.serial, b.serial)) ? a.serial : validB ? b.serial : 0;
  const SaveHeader header{SaveMagic, romCrc, uint32_t(bytes), serial + 1, crc(data, bytes)};
  const size_t offset = bank * SaveBank;
  return esp_partition_erase_range(part, offset, SaveBank) == ESP_OK &&
    writeBytes(part, offset + sizeof(header), data, bytes) &&
    esp_partition_write(part, offset, &header, sizeof(header)) == ESP_OK;
}
}
#endif
