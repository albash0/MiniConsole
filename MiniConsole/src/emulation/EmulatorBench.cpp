#if defined(MINICONSOLE_USB_BENCH) && defined(MINICONSOLE_TFT114)
#include "EmulatorBench.h"
#include "Cartridge.h"
#include <Arduino.h>
#include <Preferences.h>
#include <lwip/sockets.h>
#include <esp_netif.h>
#include <fcntl.h>
#include <esp_heap_caps.h>

namespace EmulatorBench {
namespace {
constexpr size_t Bytes = 32768;
void prepare(uint8_t *rom, bool color) {
  memset(rom, 0, Bytes);
  rom[0x100] = 0xc3; rom[0x101] = 0x50; rom[0x102] = 1;
  memcpy(rom + 0x134, "POCKET TEST", 11);
  rom[0x143] = color ? 0x80 : 0;
  rom[0x147] = 3;
  rom[0x149] = 2;
  for (int i = 0x134; i <= 0x14c; ++i) rom[0x14d] -= rom[i] + 1;

  const uint8_t program[] = {
    0xf3, 0x31, 0xfe, 0xff,             // Disable interrupts, set stack.
    0xaf, 0xe0, 0x40,                  // Blank LCD while setting palette and tile.
    0x3e, 0xe4, 0xe0, 0x47,            // DMG palette.
    0x3e, 0x80, 0xe0, 0x68,            // Auto increment CGB palette register.
    0x21, 0x00, 0x02, 0x06, 8,         // Load eight original palette bytes.
    0x2a, 0xe0, 0x69, 0x05, 0x20, 0xfa,
    0x21, 0x00, 0x80, 0x06, 8,         // Write eight patterned rows into tile 0.
    0x3e, 0xaa, 0x22, 0x3e, 0x33, 0x22, 0x05, 0x20, 0xf7,
    0x3e, 0x91, 0xe0, 0x40,            // Display repeated tile.
    0x3e, 0x0a, 0xea, 0x00, 0x00,      // Enable cartridge RAM.
    0x3e, 0x10, 0xe0, 0x00,            // Select action buttons.
    0xf0, 0x00, 0xcb, 0x47, 0x20, 0xfa,// Wait for A.
    0x3e, 0x42, 0xea, 0x00, 0xa0,      // Record A to cartridge RAM.
    0x18, 0xfe
  };
  memcpy(rom + 0x150, program, sizeof(program));
  const uint8_t palette[] = {0xff, 0x7f, 0x1f, 0, 0xe0, 3, 0, 0x7c};
  memcpy(rom + 0x200, palette, sizeof(palette));
}

bool sendAll(int fd, const void *data, size_t bytes) {
  auto *remaining = static_cast<const char *>(data);
  while (bytes) {
    int written = send(fd, remaining, bytes, 0);
    if (written <= 0) return false;
    remaining += written;
    bytes -= size_t(written);
  }
  return true;
}

bool exchange(const char *header, const uint8_t *data, size_t bytes, const char *result) {
  int fd = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
  if (fd < 0) return false;
  struct timeval timeout{3, 0};
  setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));
  setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &timeout, sizeof(timeout));
  sockaddr_in target{};
  target.sin_family = AF_INET;
  target.sin_port = htons(80);
  target.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
  fcntl(fd, F_SETFL, O_NONBLOCK);
  bool connected = connect(fd, reinterpret_cast<sockaddr *>(&target), sizeof(target)) == 0;
  if (!connected && errno == EINPROGRESS) {
    fd_set writes;
    FD_ZERO(&writes);
    FD_SET(fd, &writes);
    struct timeval connectTimeout{1, 0};
    if (select(fd + 1, nullptr, &writes, nullptr, &connectTimeout) == 1) {
      int error = 0;
      socklen_t length = sizeof(error);
      connected = getsockopt(fd, SOL_SOCKET, SO_ERROR, &error, &length) == 0 && !error;
    }
  }
  fcntl(fd, F_SETFL, 0);
  bool ok = connected && sendAll(fd, header, strlen(header)) && sendAll(fd, data, bytes);
  char response[4600]{};
  size_t received = 0;
  while (ok && received < sizeof(response) - 1) {
    int count = recv(fd, response + received, sizeof(response) - received - 1, 0);
    if (count <= 0) break;
    received += count;
  }
  close(fd);
  Serial.printf("GB_HTTP received=%u response=%.31s\n", unsigned(received), response);
  return ok && strstr(response, result);
}
}
void upload(bool color) {
  const auto old = Cartridge::readInfo();
  if (old.size && strcmp(old.title, "POCKET TEST") != 0) {
    Serial.println("GB_HTTP skipped: user cartridge already installed");
    return;
  }
  auto *rom = static_cast<uint8_t *>(heap_caps_calloc(1, Bytes, MALLOC_CAP_SPIRAM));
  if (!rom) return;
  const char *post = "POST /rom HTTP/1.1\r\nHost: 192.168.4.1\r\nX-ROM-Upload: 1\r\nContent-Type: application/octet-stream\r\nContent-Length: 32768\r\nConnection: close\r\n\r\n";
  bool page = exchange("GET / HTTP/1.1\r\nHost: 192.168.4.1\r\nConnection: close\r\n\r\n", nullptr, 0, "Upload a Game Boy ROM");
  prepare(rom, color);
  bool valid = exchange(post, rom, Bytes, "ROM installed.");
  if (!valid) {
    const char *error = Cartridge::install(rom, Bytes);
    Serial.printf("GB_DIRECT_FIXTURE %s\n", error ? error : "installed");
  }
  const auto installed = Cartridge::readInfo();
  rom[0x14d] ^= 1;
  bool reject = exchange(post, rom, Bytes, "invalid Game Boy header");
  if (!valid) Serial.printf("GB_DIRECT_REJECT %s\n", Cartridge::install(rom, Bytes));
  auto preserved = Cartridge::readInfo();
  Serial.printf("GB_HTTP_TEST color=%u page=%u installed=%u reject=%u preserved=%u\n",
     color, page, valid && installed.size == Bytes, reject, installed.size && installed.crc == preserved.crc);
  free(rom);
}
void clean() {
  auto current = Cartridge::readInfo();
  if (!current.size || strcmp(current.title, "POCKET TEST") != 0) return;
  Preferences preferences;
  if (preferences.begin("emulator", false)) preferences.remove("rom");
}
}
#endif
