#include "../EspLightsProtocol.h"
#include <cassert>
#include <cstring>

int main() {
  EspLights::Command command;
  const unsigned char expected[] = {0, 3, 180, 50, 250, 150, 0, 50, 0, 0, 20, 128, 0};
  assert(!memcmp(&command, expected, sizeof(expected)));
  EspLights::EncryptedCommand secure;
  secure.session = 1;
  secure.sequence = 2;
  secure.command = command;
  const unsigned char header[] = {0x41, 0xc0, 1, 0, 0, 0, 2, 0, 0, 0};
  assert(!memcmp(&secure, header, sizeof(header)));
  assert(!memcmp(reinterpret_cast<const uint8_t *>(&secure) + sizeof(header), expected, sizeof(expected)));
  EspLights::Telemetry telemetry{0xA17C, -1220, 4060, 7};
  assert(telemetry.valid());
  telemetry.humidity = 10001;
  assert(!telemetry.valid());
}
