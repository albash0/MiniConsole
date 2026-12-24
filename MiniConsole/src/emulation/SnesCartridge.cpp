#if defined(MINICONSOLE_TFT114) && !defined(MINICONSOLE_LEGACY_DOOM)
#include "SnesCartridge.h"
#include <Preferences.h>
#include <esp_heap_caps.h>
#include <esp_partition.h>
#include <esp_rom_crc.h>
#include <memory>

namespace SnesCartridge {
namespace {
constexpr uint32_t Magic = 0x534E5331;
constexpr size_t Bank = 32768, CopierHeader = 512;
constexpr char Key[] = "snes";
struct Header {
  Cartridge::Info info;
  uint8_t hirom;
};
esp_partition_mmap_handle_t mapping = 0;

const esp_partition_t *partition() {
  return esp_partition_find_first(ESP_PARTITION_TYPE_DATA, esp_partition_subtype_t(0x40), nullptr);
}
Header metadata() {
  Preferences prefs;
  Header h{};
  if (prefs.begin("emulator", true) && prefs.getBytesLength(Key) == sizeof(h))
    prefs.getBytes(Key, &h, sizeof(h));
  if (h.info.magic != Magic || h.info.size < Bank || h.info.size > Limit ||
      h.info.size % Bank || h.info.title[16] != 0 || h.hirom > 1) h = {};
  return h;
}

int score(const uint8_t *h, bool hirom) {
  const bool mapValid = hirom ? h[21] == 0x21 || h[21] == 0x31 : h[21] == 0x20 || h[21] == 0x30;
  if (!mapValid || !(h[61] & 0x80) || h[23] < 5 || h[23] > 15) return -1;
  int value = 1;
  if (((h[28] | h[29] << 8) ^ (h[30] | h[31] << 8)) == 0xffff) value += 4;
  return value;
}

bool readAll(Reader read, void *context, uint8_t *data, size_t bytes) {
  while (bytes) {
    const int n = read(context, data, bytes);
    if (n <= 0 || size_t(n) > bytes) return false;
    data += n; bytes -= n;
  }
  return true;
}
}

Cartridge::Info readInfo() { return metadata().info; }

const uint8_t *open(const Cartridge::Info &info, bool &hirom) {
  close();
  const auto h = metadata();
  const auto *part = partition();
  if (!part || !h.info.size || h.info.crc != info.crc || h.info.size != info.size ||
      part->size < HeaderSample || info.size > part->size) return nullptr;
  const void *result = nullptr;
  const size_t length = info.size < HeaderSample ? HeaderSample : info.size;
  if (esp_partition_mmap(part, 0, length, ESP_PARTITION_MMAP_DATA, &result, &mapping) != ESP_OK) return nullptr;
  const auto *rom = static_cast<const uint8_t *>(result);
  if (esp_rom_crc32_le(0, rom, info.size) != info.crc) { close(); return nullptr; }
  hirom = h.hirom;
  return rom;
}

void close() {
  if (mapping) esp_partition_munmap(mapping);
  mapping = 0;
}

const char *install(size_t bytes, Reader read, void *context) {
  const size_t skip = bytes % Bank == CopierHeader ? CopierHeader : 0;
  bytes -= skip;
  if (bytes < Bank || bytes > Limit || bytes % Bank)
    return "Choose an uncompressed SNES ROM from 32 KiB to 2 MiB.";
  const auto *part = partition();
  if (!part || bytes > part->size) return "SNES cartridge storage is unavailable.";
  const size_t sample = bytes < HeaderSample ? bytes : HeaderSample;
  std::unique_ptr<uint8_t, decltype(&free)> buffer(
      static_cast<uint8_t *>(heap_caps_malloc(sample, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT)), free);
  if (!buffer) return "The console is out of memory.";
  if ((skip && !readAll(read, context, buffer.get(), skip)) || !readAll(read, context, buffer.get(), sample))
    return "Upload interrupted. Try again.";
  const int lo = score(buffer.get() + 0x7fc0, false);
  const int hi = sample > Bank ? score(buffer.get() + 0xffc0, true) : -1;
  if (lo < 0 && hi < 0) return "Use a standard LoROM or HiROM file.";
  Header h{};
  h.hirom = hi > lo;
  const uint8_t *header = buffer.get() + (h.hirom ? 0xffc0 : 0x7fc0);
  if (header[22] > 2 || header[24] > 6) return "This cartridge uses unsupported hardware.";
  h.info.magic = Magic;
  h.info.size = bytes;
  for (uint8_t i = 0; i < 16 && header[i]; ++i) h.info.title[i] = header[i] >= 32 && header[i] < 127 ? header[i] : '?';
  for (int i = 15; i >= 0 && (h.info.title[i] == ' ' || !h.info.title[i]); --i) h.info.title[i] = 0;
  if (!*h.info.title) strcpy(h.info.title, "Untitled ROM");

  Preferences prefs;
  if (!prefs.begin("emulator", false)) return "ROM metadata is unavailable.";
  if (esp_partition_erase_range(part, 0, bytes) != ESP_OK) return "Flash erase failed.";
  // Move each flash write through internal RAM so the source remains available
  // while the PSRAM and flash caches are suspended.
  alignas(4) uint8_t chunk[1024];
  for (size_t offset = 0; offset < bytes; offset += sizeof(chunk)) {
    if (offset < sample) memcpy(chunk, buffer.get() + offset, sizeof(chunk));
    else if (!readAll(read, context, chunk, sizeof(chunk))) return "Upload interrupted. Try again.";
    h.info.crc = esp_rom_crc32_le(h.info.crc, chunk, sizeof(chunk));
    if (esp_partition_write(part, offset, chunk, sizeof(chunk)) != ESP_OK) return "Flash write failed.";
  }
  if (prefs.putBytes(Key, &h, sizeof(h)) != sizeof(h)) return "Could not save cartridge information.";
  return nullptr;
}
}
#endif
