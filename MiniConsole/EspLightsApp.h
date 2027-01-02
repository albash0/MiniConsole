#pragma once
#include "EspLightsProtocol.h"

#if __has_include("EspLightsPeers.h")
#include "EspLightsPeers.h"
#define MINICONSOLE_ESPLIGHTS_ENCRYPTED
#endif

namespace EspLightsApp {
using namespace EspLights;
enum Row : uint8_t { TargetRow, ZoneRow, ModeRow, Brightness, Color, Red, Green, Blue, Speed, Sensitivity, LedCount, Scatter, Auto, Rows };
constexpr const char *Labels[] = {"Receiver", "Zone", "Mode", "Brightness", "Color", "Red", "Green", "Blue",
                                  "Rainbow speed", "Music sensitivity", "LED count", "Scatter", "Presence auto"};
constexpr const char *Targets[] = {"A", "L", "Both"};
constexpr const char *Zones[] = {"1", "2", "3", "All"};
constexpr const char *ModeNames[] = {"Off", "Stable", "Rainbow", "Breath", "Music"};
struct Preset { const char *label; uint8_t r, g, b; };
constexpr Preset Colors[] = {{"Custom",180,50,250}, {"Red",255,0,0}, {"Green",0,255,0},
                             {"Blue",0,0,255}, {"Purple",180,50,250}, {"White",255,255,255},
                             {"Warm",255,147,41}, {"Cyan",0,255,255}, {"Yellow",255,255,0},
                             {"Orange",255,120,0}, {"Pink",255,80,150}, {"Teal",0,150,130}};
constexpr uint8_t ColorCount = sizeof(Colors) / sizeof(Colors[0]);
// Each receiver keeps an independent local draft. Changing the target or the
// zone alone sends nothing, so browsing cannot overwrite a strip's settings.
Command drafts[3][4];
uint8_t colors[3][4]{};
bool automatic = false;
uint8_t target = ReceiverA, zone = AllZones, selected = 0;
bool radioError = false, pending = false;
uint8_t sent = 0, queuedColor = 0;
uint32_t queuedAt = 0, sentAt = 0, heard = 0, feedbackAt = 0;
const char *feedback = nullptr;
Command queued;
Telemetry telemetry{};
#ifdef MINICONSOLE_ESPLIGHTS_ENCRYPTED
uint32_t session = 0, sequence = 0, readSession = 0, readSequence = 0;
#endif

bool startRadio() {
#ifdef MINICONSOLE_ESPLIGHTS_ENCRYPTED
  session = esp_random();
  if (!session) session = 1;
  sequence = 0;
  readSession = readSequence = 0;
  if (!BattleRadio::begin(sizeof(EncryptedCommand), false, {Channel, false}, sizeof(EncryptedTelemetry))) return false;
#ifndef MINICONSOLE_HOST_TEST
  if (esp_now_set_pmk(EspLightsPeers::Pmk) != ESP_OK) return false;
  for (const auto &receiver : EspLightsPeers::Receivers) {
    if (receiver.target > ReceiverL) return false;
    esp_now_peer_info_t peer{};
    memcpy(peer.peer_addr, receiver.mac, sizeof(peer.peer_addr));
    memcpy(peer.lmk, receiver.lmk, sizeof(peer.lmk));
    peer.channel = Channel;
    peer.ifidx = WIFI_IF_STA;
    peer.encrypt = true;
    if (esp_now_add_peer(&peer) != ESP_OK) return false;
  }
#endif
  return true;
#else
  return BattleRadio::begin(sizeof(Command), false, {Channel, false}, sizeof(Telemetry));
#endif
}

void open() {
  selected = 0;
  pending = false;
  heard = 0;
  feedback = nullptr;
  telemetry = {};
  radioError = !startRadio();
  if (radioError) BattleRadio::stop();
  changeScreen(ESPLIGHTS_SCREEN);
}

uint8_t bounded(uint8_t current, int delta, uint8_t max = 255) {
  const int value = current + delta;
  return value < 0 ? 0 : value > max ? max : value;
}

void edit(int direction) {
  if (selected == TargetRow) { target = (target + 3 + direction) % 3; return; }
  if (selected == ZoneRow) { zone = (zone + 4 + direction) % 4; return; }
  Command &d = drafts[target][zone];
  switch (selected) {
    case ModeRow: d.mode = (d.mode + Modes + direction) % Modes; break;
    case Brightness: d.brightness = bounded(d.brightness, direction * 8); break;
    case Color: {
      uint8_t &color = colors[target][zone];
      color = (color + ColorCount + direction) % ColorCount;
      const auto &preset = Colors[color];
      d.red = preset.r; d.green = preset.g; d.blue = preset.b;
      break;
    }
    case Red: d.red = bounded(d.red, direction * 8); colors[target][zone] = 0; break;
    case Green: d.green = bounded(d.green, direction * 8); colors[target][zone] = 0; break;
    case Blue: d.blue = bounded(d.blue, direction * 8); colors[target][zone] = 0; break;
    case Speed: d.rainbowSpeed = bounded(d.rainbowSpeed, direction * 4); break;
    case Sensitivity: d.sensitivity = bounded(d.sensitivity, direction * 4); break;
    case LedCount: d.lightCount = bounded(d.lightCount, direction, 50); break;
    case Scatter: d.scatter = bounded(d.scatter, direction, 100); break;
    case Auto: automatic = direction > 0; break;
  }
}

const char *value(Row row, char (&out)[8]) {
  const Command &d = drafts[target][zone];
  unsigned number = 0;
  switch (row) {
    case TargetRow: return Targets[target];
    case ZoneRow: return Zones[zone];
    case ModeRow: return ModeNames[d.mode];
    case Auto: return automatic ? "On" : "Off";
    case Color: return Colors[colors[target][zone]].label;
    case Brightness:
      snprintf(out, sizeof(out), "%u%%", (unsigned(d.brightness) * 100 + 127) / 255);
      return out;
    case Red: number = d.red; break;
    case Green: number = d.green; break;
    case Blue: number = d.blue; break;
    case Speed: number = d.rainbowSpeed; break;
    case Sensitivity: number = d.sensitivity; break;
    case LedCount: number = d.lightCount; break;
    case Scatter: number = d.scatter; break;
    default: return "";
  }
  snprintf(out, sizeof(out), "%u", number);
  return out;
}

void pollTelemetry(uint32_t now) {
  BattleRadio::Message packet;
  while (BattleRadio::poll(packet)) {
#ifdef MINICONSOLE_ESPLIGHTS_ENCRYPTED
    if (packet.length != sizeof(EncryptedTelemetry)) continue;
    bool primary = false;
    for (const auto &r : EspLightsPeers::Receivers)
      if (r.target == ReceiverA && !memcmp(r.mac, packet.mac, 6)) primary = true;
    if (!primary) continue;
    EncryptedTelemetry wire;
    memcpy(&wire, packet.data, sizeof(wire));
    const Telemetry next{wire.magic, wire.temperature, wire.humidity, wire.flags};
    if (!next.valid() || !wire.session || !wire.sequence ||
        (readSession == wire.session && wire.sequence <= readSequence)) continue;
    readSession = wire.session;
    readSequence = wire.sequence;
#else
    if (packet.length != sizeof(Telemetry)) continue;
    Telemetry next;
    memcpy(&next, packet.data, sizeof(next));
    if (!next.valid()) continue;
#endif
    telemetry = next;
    heard = now;
  }
}

bool sendQueued(uint32_t now) {
  if (now - queuedAt > 1200) return false;
#ifdef MINICONSOLE_ESPLIGHTS_ENCRYPTED
  for (const auto &r : EspLightsPeers::Receivers) {
    if (queued.target != Both && queued.target != r.target) continue;
    if (sent & (1u << r.target)) continue;
    EncryptedCommand wire;
    wire.session = session;
    wire.sequence = ++sequence;
    wire.command = queued;
    if (BattleRadio::sendRaw(r.mac, reinterpret_cast<const uint8_t *>(&wire), sizeof(wire))) sent |= 1u << r.target;
    break;
  }
  return sent == (queued.target == Both ? 3 : 1u << queued.target);
#else
  if (sent && now - sentAt < 45) return false;
  if (BattleRadio::sendRaw(nullptr, reinterpret_cast<const uint8_t *>(&queued), sizeof(queued))) {
    sentAt = now;
    ++sent;
  }
  return sent >= 3;
#endif
}

void handle(uint32_t now) {
  if (buttons[B].pressed) {
    pending = false;
    BattleRadio::stop();
    changeScreen(TOOLS_SCREEN);
    return;
  }
  if (radioError) {
    if (buttons[A].pressed) open();
    return;
  }
  pollTelemetry(now);
  const int move = int(buttons[DOWN].pressed) - int(buttons[UP].pressed);
  if (move && !pending) {
    selected = (selected + Rows + move) % Rows;
    playSound(Sound::Navigate, now);
  }
  const int arrow = (buttons[RIGHT].pressed || buttons[RIGHT].repeated) -
                    (buttons[LEFT].pressed || buttons[LEFT].repeated);
  if (arrow && !pending) edit(arrow);
  if (buttons[A].pressed && !pending) {
    queued = drafts[target][zone];
    queued.target = target;
    queued.zone = zone;
    queued.automatic = automatic;
    queuedColor = colors[target][zone];
    queuedAt = now;
    sent = 0;
    pending = true;
  }
  if (pending && sendQueued(now)) {
    pending = false;
    feedbackAt = now;
    feedback = "SENT";
    for (uint8_t receiver = 0; receiver <= Both; ++receiver) {
      if (queued.target != Both && receiver != queued.target) continue;
      drafts[receiver][queued.zone] = queued;
      colors[receiver][queued.zone] = queuedColor;
      if (queued.zone == AllZones) {
        for (uint8_t z = 0; z < AllZones; ++z) {
          drafts[receiver][z] = queued;
          colors[receiver][z] = queuedColor;
        }
      }
    }
    playSound(Sound::Confirm, now);
  } else if (pending && now - queuedAt > 1200) {
    pending = false;
    feedbackAt = now;
    feedback = "SEND FAILED";
    playSound(Sound::Error, now);
  }
}
}
