#pragma once
#include <stdint.h>

// Copy to EspLightsPeers.h and supply your receiver addresses and keys.
// Register the console's station MAC and matching LMK on each receiver.
namespace EspLightsPeers {
struct Peer {
  uint8_t target; // 0 = receiver A, 1 = receiver L
  uint8_t mac[6];
  uint8_t lmk[16];
};

constexpr uint8_t Pmk[16] = {};
constexpr Peer Receivers[] = {
  {0, {0x02, 0, 0, 0, 0, 0x0A}, {}},
  {1, {0x02, 0, 0, 0, 0, 0x0B}, {}},
};
}
