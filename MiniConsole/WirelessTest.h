#pragma once
#include "BattleRadio.h"

namespace WirelessTest {
// Nearly the same airtime as a game snapshot, with a distinct packet length.
constexpr uint8_t PACKET_SIZE = BattleRadio::MAX_PACKET - 1;
constexpr uint8_t WINDOW = 32;
constexpr uint32_t NO_SIGNAL_MS = 1500;

inline void encode(uint32_t session, uint32_t sequence, uint8_t *data) {
  memcpy(data, "MCWT", 4);
  BlockBattle::put32(data + 4, session);
  BlockBattle::put32(data + 8, sequence);
}

struct Receiver {
  uint8_t peer[6]{};
  uint8_t span = 0;
  int8_t rssi = BattleRadio::UNKNOWN_SIGNAL;
  uint32_t session = 0, highest = 0, received = 0, lastAt = 0;

  bool fresh(uint32_t now) const { return span && now - lastAt < NO_SIGNAL_MS; }

  bool accept(const BattleRadio::Message &message, uint32_t now) {
    if (message.length != PACKET_SIZE || memcmp(message.data, "MCWT", 4)) return false;
    const uint32_t senderSession = BlockBattle::get32(message.data + 4);
    const uint32_t sequence = BlockBattle::get32(message.data + 8);
    if (!senderSession || (fresh(now) && memcmp(peer, message.mac, sizeof(peer)))) return false;

    if (!span || senderSession != session || memcmp(peer, message.mac, sizeof(peer))) {
      rssi = BattleRadio::UNKNOWN_SIGNAL;
      memcpy(peer, message.mac, sizeof(peer));
      session = senderSession;
      highest = sequence;
      received = 1;
      span = 1;
    } else if (int32_t(sequence - highest) > 0) {
      const uint32_t advance = sequence - highest;
      received = advance >= WINDOW ? 1U : (received << advance) | 1U;
      span = advance >= WINDOW - span ? WINDOW : span + advance;
      highest = sequence;
    } else {
      const uint32_t offset = highest - sequence;
      if (offset >= span || (received & (1UL << offset))) return false;
      received |= 1UL << offset;
    }
    lastAt = now;
    if (rssi == BattleRadio::UNKNOWN_SIGNAL) rssi = message.rssi;
    else if (message.rssi != BattleRadio::UNKNOWN_SIGNAL) rssi = (3 * int(rssi) + message.rssi) / 4;
    return true;
  }

  uint8_t lossPercent() const {
    if (!span) return 0;
    const uint32_t lost = span - __builtin_popcount(received);
    return (100 * lost + span / 2) / span;
  }
};
}
