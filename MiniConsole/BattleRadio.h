#pragma once
#include "BlockBattle.h"
#ifndef MINICONSOLE_HOST_TEST
#include <esp_now.h>
#include <esp_wifi.h>
#include <esp_event.h>
#include <esp_netif.h>
#include <esp_mac.h>
#include <freertos/FreeRTOS.h>
#include <freertos/portmacro.h>
#endif

// Callbacks copy packets only. Peer management, games, and rendering run on the loop.
namespace BattleRadio {
constexpr uint8_t MAX_PACKET = 240;
constexpr uint8_t CHANNELS[] = {1, 6, 11};
struct Profile {
  uint8_t channel = 6;
  bool longRange = false;

  uint8_t packed() const { return channel | (longRange ? 0x80 : 0); }
  static Profile unpack(uint8_t value) {
    const uint8_t channel = value & 0x7f;
    for (uint8_t allowed : CHANNELS) if (channel == allowed) return {channel, bool(value & 0x80)};
    return {};
  }
};

constexpr int8_t UNKNOWN_SIGNAL = INT8_MIN;
struct Message {
  uint8_t mac[6], data[MAX_PACKET], length = 0;
  int8_t rssi = UNKNOWN_SIGNAL;
};
inline Profile gameProfile, activeProfile;
inline bool running = false;
// Play Together multiplexes its own repeated control frames with game traffic.
// The hook runs only on the sketch thread, outside the callback's critical section.
inline bool (*control)(const Message &) = nullptr;
#ifndef MINICONSOLE_HOST_TEST
constexpr uint8_t QUEUE_SIZE = 16;
constexpr int8_t TX_POWER = 72;  // Quarter-dBm units, subject to the driver's country limit.
inline portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;
inline Message queue[QUEUE_SIZE];
inline uint8_t head = 0, count = 0, receiveLength = 0, extraReceiveLength = 0;
inline bool sending = false;
inline const uint8_t broadcast[6] = {255, 255, 255, 255, 255, 255};

inline void receive(const esp_now_recv_info_t *info, const uint8_t *data, int length) {
  if (!info || !info->src_addr || !data) return;
  portENTER_CRITICAL(&mux);
  if (running && length > 0 && (length == receiveLength || length == extraReceiveLength)) {
    if (count == QUEUE_SIZE) { head = (head + 1) % QUEUE_SIZE; --count; }
    Message &message = queue[(head + count) % QUEUE_SIZE];
    memcpy(message.mac, info->src_addr, 6);
    memcpy(message.data, data, length);
    message.length = length;
    message.rssi = info->rx_ctrl ? info->rx_ctrl->rssi : UNKNOWN_SIGNAL;
    ++count;
  }
  portEXIT_CRITICAL(&mux);
}

inline void sent(const esp_now_send_info_t *, esp_now_send_status_t) {
  portENTER_CRITICAL(&mux);
  sending = false;
  portEXIT_CRITICAL(&mux);
}

inline bool peer(const uint8_t *mac) {
  if (esp_now_is_peer_exist(mac)) return true;
  esp_now_peer_info_t info{};
  memcpy(info.peer_addr, mac, 6);
  info.channel = activeProfile.channel;
  info.ifidx = WIFI_IF_STA;
  if (esp_now_add_peer(&info) != ESP_OK) return false;
  esp_now_rate_config_t rate{};
  rate.phymode = activeProfile.longRange ? WIFI_PHY_MODE_LR : WIFI_PHY_MODE_11B;
  rate.rate = activeProfile.longRange ? WIFI_PHY_RATE_LORA_500K : WIFI_PHY_RATE_1M_L;
  if (esp_now_set_peer_rate_config(mac, &rate) == ESP_OK || !activeProfile.longRange) return true;
  esp_now_del_peer(mac);
  return false;
}

inline void stop() {
  if (!running) return;
  portENTER_CRITICAL(&mux);
  running = false;
  sending = false;
  head = count = 0;
  portEXIT_CRITICAL(&mux);
  esp_now_unregister_send_cb();
  esp_now_unregister_recv_cb();
  esp_now_deinit();
  esp_wifi_stop();
  esp_wifi_deinit();
}

inline bool begin(uint8_t length = BlockBattle::PACKET_SIZE, bool announce = true, Profile profile = gameProfile, uint8_t extraLength = 0) {
  if (!length || length > MAX_PACKET || extraLength > MAX_PACKET) return false;
  if (running && receiveLength == length && extraReceiveLength == extraLength && activeProfile.packed() == profile.packed()) return true;
  stop();
  esp_err_t err = esp_netif_init();
  if (err != ESP_OK && err != ESP_ERR_INVALID_STATE) return false;
  err = esp_event_loop_create_default();
  if (err != ESP_OK && err != ESP_ERR_INVALID_STATE) return false;
  wifi_init_config_t config = WIFI_INIT_CONFIG_DEFAULT();
  config.static_rx_buf_num = 8;
  config.dynamic_rx_buf_num = 16;
  if (esp_wifi_init(&config) != ESP_OK) return false;
  if (esp_wifi_set_storage(WIFI_STORAGE_RAM) != ESP_OK || esp_wifi_set_mode(WIFI_MODE_STA) != ESP_OK ||
      esp_wifi_start() != ESP_OK) { esp_wifi_deinit(); return false; }
  esp_wifi_set_ps(WIFI_PS_NONE);
  esp_wifi_set_max_tx_power(TX_POWER);
  if ((profile.longRange && esp_wifi_set_protocol(WIFI_IF_STA, WIFI_PROTOCOL_LR) != ESP_OK) ||
      esp_wifi_set_channel(profile.channel, WIFI_SECOND_CHAN_NONE) != ESP_OK || esp_now_init() != ESP_OK) {
    esp_wifi_stop();
    esp_wifi_deinit();
    return false;
  }
  portENTER_CRITICAL(&mux);
  receiveLength = length;
  extraReceiveLength = extraLength;
  activeProfile = profile;
  running = true;
  portEXIT_CRITICAL(&mux);
  if (!peer(broadcast) || esp_now_register_recv_cb(receive) != ESP_OK || esp_now_register_send_cb(sent) != ESP_OK) {
    stop();
    return false;
  }
  int8_t power = 0;
  esp_wifi_get_max_tx_power(&power);
  if (announce) Serial.printf("ESP-NOW ready ch%u %s maxTx=%d quarter-dBm heap=%u\n",
                              activeProfile.channel, activeProfile.longRange ? "LR 500k" : "1M",
                              power, ESP.getFreeHeap());
  return true;
}

inline bool pop(Message &message) {
  portENTER_CRITICAL(&mux);
  const bool found = count != 0;
  if (found) { message = queue[head]; head = (head + 1) % QUEUE_SIZE; --count; }
  portEXIT_CRITICAL(&mux);
  return found;
}

inline bool sendRaw(const uint8_t *mac, const uint8_t *data, int length) {
  if (!running || length != receiveLength) return false;
  const uint8_t *destination = mac ? mac : broadcast;
  if (!peer(destination)) return false;
  portENTER_CRITICAL(&mux);
  const bool available = !sending;
  if (available) sending = true;
  portEXIT_CRITICAL(&mux);
  if (!available) return false;
  if (esp_now_send(destination, data, length) == ESP_OK) return true;
  portENTER_CRITICAL(&mux);
  sending = false;
  portEXIT_CRITICAL(&mux);
  return false;
}

inline bool send(const uint8_t *mac, const BlockBattle::Packet &packet) {
  uint8_t data[MAX_PACKET]{};
  BlockBattle::encode(packet, data);
  return sendRaw(mac, data, control ? MAX_PACKET : BlockBattle::PACKET_SIZE);
}
#else
inline bool begin(uint8_t length = BlockBattle::PACKET_SIZE, bool = true, Profile profile = gameProfile, uint8_t extraLength = 0) {
  if (!length || length > MAX_PACKET || extraLength > MAX_PACKET) return false;
  activeProfile = profile;
  running = true;
  return true;
}
inline void stop() { running = false; }
inline bool pop(Message &) { return false; }
inline bool send(const uint8_t *, const BlockBattle::Packet &) { return running; }
inline bool sendRaw(const uint8_t *, const uint8_t *, int) { return running; }
#endif
inline bool poll(Message &message) {
  while(pop(message)) {
    if(control && control(message))continue;
    if(control && message.length==MAX_PACKET && !memcmp(message.data,"MCBB",4))
      message.length=BlockBattle::PACKET_SIZE;
    return true;
  }
  return false;
}
}
