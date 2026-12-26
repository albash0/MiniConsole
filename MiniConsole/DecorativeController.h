#pragma once
#include "DecorativeLights.h"
#ifndef MINICONSOLE_HOST_TEST
#include <driver/gpio.h>
#include <esp_sleep.h>
#endif

namespace DecorativeApp {
using namespace DecorativeLights;
enum Phase : uint8_t { Choose, Host, Join, Sending, Active, Stopping, SleepPlay, LoopListen };
constexpr uint16_t ListenMs = 165, NapMs = 700, CountdownMs = 2100, BeaconLead = 180, BeaconTail = 320;
Phase phase = Choose;
bool host = true, panelDark = false, error = false, sendStart = false, brightnessRow = false;
uint32_t session = 0, show = 0, sentAt = 0, launchAt = 0, listenUntil = 0, selectedAt = 0, wakeAt = 0;
uint32_t lastPlayed = 0, lastReady = 0, nextLoop = 0, heartbeatAt = 0;
uint8_t missedLoops = 0;
bool heardHost = false;
constexpr char BrightnessKey[] = "decorBright";
uint8_t preset = Christmas, brightness = DefaultBrightness, savedBrightness = DefaultBrightness;
uint8_t hostMac[6]{}, guests[4][6]{}, guestCount = 0;
Pattern cached{};
Playback playback{};
Twinkle twinkle{};

void panel(bool dark) {
  if (panelDark == dark) return;
  panelDark = dark;
  if (!displayReady) return;
#ifdef MINICONSOLE_TFT114
  oled.setPanelAwake(!dark);
#elif !defined(MINICONSOLE_HOST_TEST)
  oled.ssd1306_command(dark ? SSD1306_DISPLAYOFF : SSD1306_DISPLAYON);
#endif
}

void open() {
  BattleRadio::stop();
  phase = Choose; host = true; error = false; sendStart = false; wakeAt = 0;
  session = show = lastPlayed = 0; preset = Christmas; guestCount = 0; brightnessRow = false;
  savedBrightness = storageReady ? prefs.getUChar(BrightnessKey, DefaultBrightness) : DefaultBrightness;
  brightness = savedBrightness <= 100 ?
    ((savedBrightness + BrightnessStep / 2) / BrightnessStep) * BrightnessStep : DefaultBrightness;
  memset(hostMac, 0, sizeof(hostMac));
  cached = {};
  changeScreen(DECORATIVE_SCREEN);
}

void setLight(Color color) { rgbLedWrite(ConsoleLight::PIN, color.red, color.green, color.blue); }
void off() { setLight({}); }

void saveBrightness() {
  if (storageReady && brightness != savedBrightness && prefs.putUChar(BrightnessKey, brightness) == sizeof(brightness))
    savedBrightness = brightness;
}

uint32_t period() { return duration(preset, host ? Patterns[preset] : cached); }

void leave() {
  BattleRadio::stop();
  phase = Choose;
  panel(false);
  ConsoleLight::current.apply();
  changeScreen(LIGHT_APP);
}

bool nap(uint16_t ms) {
  if (buttons[B].raw || buttons[B].held || !ms) { delay(1); return false; }
#ifndef MINICONSOLE_HOST_TEST
#if ARDUINO_USB_CDC_ON_BOOT && ARDUINO_USB_MODE
  if (Serial.isPlugged()) {
    // Native USB loses its clock in light sleep. With a USB host supplying
    // power, keep the connection available and let the scheduler idle.
    delay(ms < 15 ? ms : 15);
    return false;
  }
#endif
  const auto pin = static_cast<gpio_num_t>(BUTTON_PINS[B]);
  gpio_wakeup_enable(pin, GPIO_INTR_LOW_LEVEL);
  esp_sleep_enable_gpio_wakeup();
  esp_sleep_enable_timer_wakeup(uint64_t(ms) * 1000);
  const esp_err_t result = esp_light_sleep_start();
  esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_TIMER);
  esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_GPIO);
  gpio_wakeup_disable(pin);
  if (result != ESP_OK) {
    // A USB host can keep the hardware awake. Keep the button responsive.
    delay(ms < 15 ? ms : 15);
    return false;
  }
#endif
  return true;
}

bool radio() { return BattleRadio::begin(PacketSize, false, BattleRadio::Profile{}); }

void send(Command command, uint16_t wait = 0) {
  Packet p;
  p.command = command; p.preset = preset; p.session = session; p.show = show; p.wait = wait; p.brightness = brightness;
  if (command == Preload) p.pattern = Patterns[preset];
  uint8_t data[PacketSize];
  encode(p, data);
  BattleRadio::sendRaw(command == Ready ? hostMac : nullptr, data, PacketSize);
}

void newShow(uint32_t now) {
  ++show; guestCount = 0; selectedAt = now; sentAt = now - 100; lastReady = now - 100;
}

void play(uint32_t scheduled) {
  if (preset == Christmas) twinkle.start(scheduled, esp_random());
  else playback.start(scheduled);
  BattleRadio::stop();
  phase = SleepPlay;
  lastPlayed = show;
  nextLoop = scheduled + period();
  missedLoops = 0;
  off(); panel(true); silenceSound();
#ifndef MINICONSOLE_HOST_TEST
  Serial.printf("Decorative join play show=%lu %s radio=off\n",
      (unsigned long)show, Names[preset]);
#endif
}

void receive(const BattleRadio::Message &message, uint32_t now) {
  Packet p;
  if (!decode(message.data, message.length, p)) return;
  if (host) {
    if (p.command != Ready || p.session != session || p.show != show || p.preset != preset || p.brightness != brightness) return;
    for (uint8_t i = 0; i < guestCount; ++i) if (!memcmp(guests[i], message.mac, 6)) return;
    if (guestCount < 4) memcpy(guests[guestCount++], message.mac, 6);
    return;
  }
  if (session && (p.session != session || memcmp(hostMac, message.mac, 6))) return;
  if (phase == Join && p.command == Preload && (show == 0 || int32_t(p.show - show) >= 0)) {
    if (!session) { session = p.session; memcpy(hostMac, message.mac, 6); }
    const bool newlyCached = show != p.show;
    show = p.show; preset = p.preset; brightness = p.brightness; cached = p.pattern;
    if (newlyCached || now - lastReady >= 90) { send(Ready); lastReady = now; }
    selectedAt = now;
    if (newlyCached) {
      panel(true);
#ifndef MINICONSOLE_HOST_TEST
      Serial.printf("Decorative join cached show=%lu %s\n", (unsigned long)show, Names[preset]);
#endif
    }
  } else if (phase == LoopListen && p.show == lastPlayed && p.command == Stop) {
    off();
    phase = Join; selectedAt = now;
    silenceSound();
#ifndef MINICONSOLE_HOST_TEST
    Serial.println("Decorative join stopped");
#endif
  } else if (phase == LoopListen && p.show == lastPlayed && p.command == Running) {
    heardHost = true;
    if (p.wait && p.wait <= BeaconLead + BeaconTail) nextLoop = now + p.wait - BeaconTail;
  } else if (phase == Join && p.command == Start && p.show == show && p.show != lastPlayed &&
             p.preset == preset && p.brightness == brightness) {
    play(now + p.wait);
  }
}

void handle(uint32_t now) {
  if (buttons[B].pressed && phase != Stopping) {
    if (host && (phase == Active || phase == Sending)) {
      phase = Stopping;
      panel(false);
      if (!radio()) { phase = Choose; error = true; return; }
      launchAt = now + period() + 1000;
      sentAt = now - 100;
    } else {
      if (host && phase == Host) saveBrightness();
      leave();
      return;
    }
  }
  if (phase == Choose) {
    if (buttons[LEFT].pressed || buttons[RIGHT].pressed || buttons[UP].pressed || buttons[DOWN].pressed)
      host = !host;
    if (!buttons[A].pressed) return;
    error = !radio();
    if (error) return;
    off();
    phase = host ? Host : Join;
    if (host) { session = esp_random() | 1; newShow(now); }
    else listenUntil = millis() + 1800;
    return;
  }

  if ((phase == SleepPlay || phase == LoopListen) && preset == Christmas && brightness &&
      twinkle.advance(now, brightness)) {
    setLight(twinkle.color);
  }

  if (phase == SleepPlay) {
    if (int32_t(now - nextLoop) >= 0) {
      if (preset != Christmas) off();
      if (!radio()) { off(); panel(false); phase = Choose; error = true; return; }
      phase = LoopListen; heardHost = false; listenUntil = millis() + ListenMs;
    } else if (preset != Christmas) {
      if (const Step *step = playback.advance(cached, now)) setLight(scale(step->color, brightness));
    }
    return;
  }

  if (phase == Join && !BattleRadio::running) {
    if (int32_t(wakeAt - now) > 0) {
      nap(wakeAt - now);
      return;
    }
    if (buttons[B].raw || digitalRead(BUTTON_PINS[B]) == LOW) return;
    if (!radio()) { panel(false); phase = Choose; error = true; return; }
    listenUntil = millis() + ListenMs;
    return;
  }

  if (phase == Active) {
    if (int32_t(now - (heartbeatAt + BeaconTail)) >= 0) {
      BattleRadio::stop();
      heartbeatAt += period();
    }
    if (int32_t(now - (heartbeatAt - BeaconLead)) >= 0 && radio() && now - sentAt >= 38) {
      const uint32_t remaining = heartbeatAt + BeaconTail - now;
      send(Running, remaining);
      sentAt = now;
    }
    return;
  }

  BattleRadio::Message incoming;
  while (BattleRadio::poll(incoming)) receive(incoming, now);
  if (phase == LoopListen && (heardHost || int32_t(now - listenUntil) >= 0)) {
    missedLoops = heardHost ? 0 : missedLoops + 1;
    BattleRadio::stop();
    if (missedLoops >= 2) {
      off();
      phase = Join; selectedAt = wakeAt = now;
    } else {
      if (preset != Christmas) playback.start(nextLoop);
      nextLoop += period();
      phase = SleepPlay;
    }
    return;
  }
  if (phase == Join) {
    if (session && now - selectedAt >= 18000) {
      // The host stopped or went away. Keep polling so a new host can connect.
      session = 0; show = lastPlayed = 0; selectedAt = now;
    }
    if (!listenUntil || int32_t(now - listenUntil) >= 0) {
      panel(true);
      BattleRadio::stop(); listenUntil = 0; wakeAt = now + NapMs;
    }
    return;
  }
  if (phase == Host) {
    if (buttons[UP].pressed || buttons[DOWN].pressed) brightnessRow = !brightnessRow;
    const int change = int(buttons[RIGHT].pressed || (brightnessRow && buttons[RIGHT].repeated)) -
                       int(buttons[LEFT].pressed || (brightnessRow && buttons[LEFT].repeated));
    if (change) {
      if (brightnessRow) {
        const int next = int(brightness) + change * BrightnessStep;
        if (next >= 0 && next <= 100) { brightness = next; newShow(now); }
      } else {
        preset = (preset + PatternCount + change) % PatternCount;
        newShow(now);
      }
    }
    if (buttons[A].pressed) {
      saveBrightness();
      sendStart = false; phase = Sending; launchAt = now + CountdownMs;
    }
  }
  if (phase == Sending && int32_t(now - launchAt) >= 0) {
    phase = Active;
    heartbeatAt = launchAt + period();
    BattleRadio::stop();
#ifndef MINICONSOLE_HOST_TEST
    Serial.printf("Decorative host sent show=%lu %s\n", (unsigned long)show, Names[preset]);
#endif
  } else if (phase == Stopping && int32_t(now - launchAt) >= 0) {
    newShow(now);
    phase = Host;
  } else if (now - sentAt >= 38) {
    if (phase == Stopping) send(Stop);
    else if (phase == Sending && sendStart) send(Start, launchAt - now);
    else send(Preload);
    sendStart = !sendStart;
    sentAt = now;
  }
}

bool idle(uint32_t now) {
  if (screen != DECORATIVE_SCREEN || !panelDark) return false;
  if (phase == SleepPlay) {
    uint32_t deadline = nextLoop;
    const uint32_t animationAt = preset == Christmas ? twinkle.next : playback.next;
    if (brightness && int32_t(animationAt - deadline) < 0) deadline = animationAt;
    if (int32_t(deadline - now) > 0) nap(deadline - now);
    else delay(1);
  } else delay(1);
  return true;
}
}
