#pragma once
#include "WirelessTest.h"

namespace WirelessApp {
constexpr char PROFILE_KEY[] = "wireless";
constexpr uint8_t CHANNEL_ROW = 0, MODE_ROW = 1, TEST_ROW = 2, ROW_COUNT = 3;
constexpr const char *LABELS[ROW_COUNT] = {"Channel", "Mode", "Link test"};
uint8_t selected = CHANNEL_ROW;
bool testing = false, radioError = false, saveFailed = false;
uint32_t session = 0, sequence = 0, nextSend = 0;
WirelessTest::Receiver receiver;

void load() {
  const uint8_t stored = storageReady ? prefs.getUChar(PROFILE_KEY, 6) : 6;
  BattleRadio::gameProfile = BattleRadio::Profile::unpack(stored);
}

void open() {
  selected = CHANNEL_ROW;
  testing = radioError = saveFailed = false;
  changeScreen(WIRELESS_LINK);
}

void save(BattleRadio::Profile profile) {
  const uint8_t value = profile.packed();
  saveFailed = !storageReady || prefs.putUChar(PROFILE_KEY, value) != sizeof(value);
  if (!saveFailed) BattleRadio::gameProfile = profile;
}

void start(uint32_t now) {
  testing = true;
  radioError = !BattleRadio::begin(WirelessTest::PACKET_SIZE);
  session = esp_random();
  if (!session) session = 1;
  sequence = 0;
  receiver = {};
  nextSend = now + session % 50;
}

const char *value(uint8_t row, char *channel) {
  if (row == CHANNEL_ROW) {
    snprintf(channel, 4, "%u", BattleRadio::gameProfile.channel);
    return channel;
  }
  if (row == MODE_ROW) return BattleRadio::gameProfile.longRange ? "Long range" : "Standard";
  return nullptr;
}

void summary(uint32_t now, char *signal, char *loss) {
  const bool fresh = receiver.fresh(now);
  if (fresh && receiver.rssi != BattleRadio::UNKNOWN_SIGNAL) snprintf(signal, 24, "%d dBm", receiver.rssi);
  else snprintf(signal, 24, "%s", fresh ? "Unavailable" : receiver.span ? "Signal lost" : "No peer yet");
  if (fresh && receiver.span >= 4) snprintf(loss, 8, "%u%%", receiver.lossPercent());
  else snprintf(loss, 8, "--");
}

void handle(uint32_t now) {
  if (testing) {
    if (buttons[B].pressed) {
      BattleRadio::stop();
      testing = false;
      return;
    }
    if (buttons[A].pressed) {
      if (radioError) start(now);
      else receiver = {};
    }
    if (radioError) return;
    BattleRadio::Message packet;
    while (BattleRadio::poll(packet)) receiver.accept(packet, now);
    if (int32_t(now - nextSend) >= 0) {
      uint8_t data[WirelessTest::PACKET_SIZE]{};
      WirelessTest::encode(session, ++sequence, data);
      BattleRadio::sendRaw(nullptr, data, sizeof(data));
      nextSend = now + 90 + esp_random() % 21;
    }
    return;
  }

  if (buttons[B].pressed) {
#ifdef MINICONSOLE_TFT114
    changeScreen(SETTINGS);
#else
    changeScreen(SYSTEM_MENU);
#endif
    return;
  }
  if (buttons[UP].pressed) selected = (selected + ROW_COUNT - 1) % ROW_COUNT;
  if (buttons[DOWN].pressed) selected = (selected + 1) % ROW_COUNT;
  if (selected == TEST_ROW) {
    if (buttons[A].pressed) start(now);
    return;
  }

  const int delta = buttons[LEFT].pressed ? -1 : (buttons[RIGHT].pressed || buttons[A].pressed) ? 1 : 0;
  if (!delta) return;
  auto profile = BattleRadio::gameProfile;
  if (selected == CHANNEL_ROW) {
    const int index = (profile.channel - 1) / 5;
    profile.channel = BattleRadio::CHANNELS[(index + delta + 3) % 3];
  } else {
    profile.longRange = !profile.longRange;
  }
  save(profile);
}
}
