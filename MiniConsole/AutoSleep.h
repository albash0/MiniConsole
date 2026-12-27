#pragma once
#ifndef MINICONSOLE_HOST_TEST
#include <driver/gpio.h>
#include <driver/rtc_io.h>
#include <esp_sleep.h>
#endif

namespace AutoSleepApp {
constexpr char SettingKey[] = "sleepMinutes";
constexpr uint8_t Minutes[] = {0, 1, 2, 5, 10, 15, 30, 60};
constexpr uint8_t Default = 3;
constexpr int OptionCount = sizeof(Minutes) / sizeof(*Minutes);
uint8_t option = Default;
uint32_t lastActivity = 0;
bool saveFailed = false;
#ifdef MINICONSOLE_TFT114
bool manualPending = false, manualFailed = false;
void requestSleep() { manualPending = true; manualFailed = false; }
#endif
#ifdef MINICONSOLE_HOST_TEST
bool sleeping = false;
#else
constexpr auto WakePin = static_cast<gpio_num_t>(BUTTON_PINS[A]);
constexpr uint64_t WakeMask = uint64_t(1) << BUTTON_PINS[A];
static_assert(BUTTON_PINS[A] <= 21, "A must use an ESP32-S3 RTC GPIO");
#endif

void load(uint32_t now) {
  option = Default;
  const uint8_t saved = storageReady ? prefs.getUChar(SettingKey, Minutes[Default]) : Minutes[Default];
  for (int i = 0; i < OptionCount; ++i)
    if (Minutes[i] == saved) option = i;
  lastActivity = now;
  saveFailed = false;
#ifdef MINICONSOLE_TFT114
  manualPending = manualFailed = false;
#endif
#ifdef MINICONSOLE_HOST_TEST
  sleeping = false;
#endif
}

void adjust(int delta, bool retry, uint32_t now) {
  if (!retry || !saveFailed) option = (option + OptionCount + delta) % OptionCount;
  lastActivity = now;
  const uint8_t minutes = Minutes[option];
  saveFailed = !storageReady || prefs.putUChar(SettingKey, minutes) != sizeof(minutes) ||
               prefs.getUChar(SettingKey, 0xff) != minutes;
  playSound(saveFailed ? Sound::Error : Sound::Confirm, now);
}

const char *value(char (&label)[8]) {
  if (!Minutes[option]) return "Off";
  snprintf(label, sizeof(label), "%u min", Minutes[option]);
  return label;
}

void restorePins() {
#ifndef MINICONSOLE_HOST_TEST
  rtc_gpio_deinit(WakePin);
#ifdef MINICONSOLE_TFT114
  pinMode(ConsoleTFT114::BACKLIGHT, OUTPUT);
  digitalWrite(ConsoleTFT114::BACKLIGHT, LOW);
  gpio_hold_dis(static_cast<gpio_num_t>(ConsoleTFT114::BACKLIGHT));
  gpio_deep_sleep_hold_dis();
#endif
#endif
}

bool sessionActive() {
  if (BattleRadio::running || screen == DECORATIVE_SCREEN) return true;
#ifdef MINICONSOLE_GAME_BOY
  if (screen == GB_UPLOAD) return true;
#endif
#ifdef MINICONSOLE_SNES
  if (screen == SNES_UPLOAD) return true;
#endif
#if !defined(MINICONSOLE_HOST_TEST) && ARDUINO_USB_CDC_ON_BOOT && ARDUINO_USB_MODE
  if (Serial) return true;
#endif
  return false;
}

bool saveResumePoint(uint32_t now) {
  if (screen == CONTINUE_PROMPT && checkpointAvailable && checkpoint.gameId == checkpointId(menuItem))
    return rememberBootResume(checkpoint.gameId);
  if (!canResumeFrom(screen, menuItem)) return true;
  if (screen == PAUSED || screen == BLOCKS_PAUSED || screen == NEW_PAUSED) {
    if (pauseSaved && checkpointAvailable && bootResumeGame == checkpointId(menuItem)) return true;
  }
  return saveCheckpoint(screen == PAUSED ? snakePausedAt : screen == BLOCKS_PAUSED ? blocksPausedAt : now);
}

#ifndef MINICONSOLE_HOST_TEST
void cancelWake() {
  esp_sleep_disable_ext1_wakeup_io(WakeMask);
  rtc_gpio_deinit(WakePin);
  pinMode(BUTTON_PINS[A], INPUT_PULLUP);
}
#endif

bool sleep(uint32_t now) {
  if (!saveResumePoint(now)) return false;
#ifdef MINICONSOLE_TFT114
  PlayStats::flush(now);
#endif
#ifndef MINICONSOLE_HOST_TEST
  // EXT1 retains the wake pin's pull-up while the digital GPIO block is off.
  if (rtc_gpio_init(WakePin) != ESP_OK ||
      rtc_gpio_set_direction(WakePin, RTC_GPIO_MODE_INPUT_ONLY) != ESP_OK ||
      rtc_gpio_pulldown_dis(WakePin) != ESP_OK || rtc_gpio_pullup_en(WakePin) != ESP_OK ||
      esp_sleep_enable_ext1_wakeup_io(WakeMask, ESP_EXT1_WAKEUP_ANY_LOW) != ESP_OK ||
      rtc_gpio_get_level(WakePin) == 0) {
    cancelWake();
    Serial.println("Auto sleep deferred: wake button or RTC setup");
    return false;
  }
#endif
#ifdef MINICONSOLE_GAME_BOY
  if ((screen == GB_PLAY || screen == GB_PAUSE) && !EmulatorApp::leaveGame()) {
    cancelWake();
    return false;
  }
#endif
  silenceSound();
  rgbLedWrite(ConsoleLight::PIN, 0, 0, 0);
#ifdef MINICONSOLE_TFT114
  if (displayReady) oled.setPanelAwake(false);
  pinMode(ConsoleTFT114::BACKLIGHT, OUTPUT);
  digitalWrite(ConsoleTFT114::BACKLIGHT, LOW);
#ifndef MINICONSOLE_HOST_TEST
  gpio_hold_en(static_cast<gpio_num_t>(ConsoleTFT114::BACKLIGHT));
  gpio_deep_sleep_hold_en();
#endif
#elif !defined(MINICONSOLE_HOST_TEST)
  if (displayReady) oled.ssd1306_command(SSD1306_DISPLAYOFF);
#endif
#ifdef MINICONSOLE_HOST_TEST
  sleeping = true;
  return true;
#else
  Serial.println("Auto sleep: press A to wake");
  esp_deep_sleep_start();
#endif
}

bool service(uint32_t now) {
#ifdef MINICONSOLE_HOST_TEST
  if (sleeping) return true;
#endif
  const uint32_t interval = uint32_t(Minutes[option]) * 60000;
  bool activeInput = wakeButtonsPending;
  for (const auto &button : buttons)
    if (button.raw || button.held || button.pressed) activeInput = true;
#ifdef MINICONSOLE_TFT114
  if (manualPending && BattleRadio::running) manualPending = false;
  if (manualPending) {
    if (activeInput) return false; // Wait for A to be released before arming wake.
    manualPending = false;
    lastActivity = now;
    if (sleep(now)) return true;
    manualFailed = true;
    playSound(Sound::Error, now);
    return false;
  }
#endif
  if (!interval || activeInput || sessionActive()) {
    lastActivity = now;
#ifdef MINICONSOLE_TFT114
    TFTDisplayOptions::dim(false);
#endif
    return false;
  }
#ifdef MINICONSOLE_TFT114
  const uint32_t dimFor = interval / 4 < 30000 ? interval / 4 : 30000;
  TFTDisplayOptions::dim(now - lastActivity >= interval - dimFor);
#endif
  if (now - lastActivity < interval) return false;
  // A save or wake-configuration failure gets a full interval before retry.
  lastActivity = now;
  return sleep(now);
}
} // namespace AutoSleepApp
