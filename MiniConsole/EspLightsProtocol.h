#pragma once
#include <stdint.h>

namespace EspLights {
enum Target : uint8_t { ReceiverA, ReceiverL, Both };
enum Mode : uint8_t { Off, Stable, Rainbow, Breath, Music, Modes };
constexpr uint8_t Channel = 1, AllZones = 3;

struct __attribute__((packed)) Command {
  uint8_t target = ReceiverA, zone = AllZones;
  uint8_t red = 180, green = 50, blue = 250, brightness = 150, mode = Off;
  uint16_t lightCount = 50;
  uint8_t scatter = 0, rainbowSpeed = 20, sensitivity = 128, automatic = 0;
};

struct __attribute__((packed)) Telemetry {
  uint16_t magic;
  int16_t temperature;
  uint16_t humidity;
  uint8_t flags;

  bool valid() const { return magic == 0xA17C && humidity <= 10000 && (flags & ~7u) == 0; }
};

struct __attribute__((packed)) EncryptedCommand {
  uint16_t magic = 0xC041;
  uint32_t session = 0, sequence = 0;
  Command command;
};

struct __attribute__((packed)) EncryptedTelemetry {
  uint16_t magic;
  uint32_t session, sequence;
  int16_t temperature;
  uint16_t humidity;
  uint8_t flags;
};

static_assert(sizeof(Command) == 13 && sizeof(Telemetry) == 7 &&
              sizeof(EncryptedCommand) == 23 && sizeof(EncryptedTelemetry) == 15,
              "Match the ESP Lights receiver wire format");
}
