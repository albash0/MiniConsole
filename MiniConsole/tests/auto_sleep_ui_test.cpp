#include "../MiniConsole.ino"
#include <cassert>
#include <cstdio>

static constexpr uint32_t Minute = 60000;

static void reboot(esp_reset_reason_t reason = ESP_RST_POWERON, uint32_t now = 0) {
  clockNow = now;
  simulatedResetReason = reason;
  prefs = {};
  BattleRadio::stop();
  setup();
}

static void at(uint32_t now) {
  clockNow = now;
  loop();
}

static void advance(uint32_t ms) { at(clockNow + ms); }

static void tap(Key key) {
  pinLevels[BUTTON_PINS[key]] = LOW;
  advance(1);
  advance(18);
  pinLevels[BUTTON_PINS[key]] = HIGH;
  advance(1);
  advance(18);
}

static void openSleepSetting() {
  changeScreen(SETTINGS);
  settingItem = 0;
  while (settingItem != autoSleepSettingItem()) tap(DOWN);
  render(clockNow);
}

static uint8_t timeout() { return AutoSleepApp::Minutes[AutoSleepApp::option]; }

int main() {
  Preferences::flash.clear();
  reboot();
  assert(timeout() == 5);
  openSleepSetting();
  tap(RIGHT);
  assert(timeout() == 10 && prefs.getUChar(AutoSleepApp::SettingKey, 0) == 10);
  reboot();
  assert(timeout() == 10);
  openSleepSetting();
  tap(LEFT);
  tap(LEFT);
  tap(LEFT);
  assert(timeout() == 1);
  Preferences::failNextWrite = true;
  tap(LEFT);
  assert(!timeout() && AutoSleepApp::saveFailed);
  assert(prefs.getUChar(AutoSleepApp::SettingKey, 0xff) == 1);
  tap(A);
  assert(!timeout() && !AutoSleepApp::saveFailed);
  reboot();
  at(20 * Minute);
  assert(!timeout() && !AutoSleepApp::sleeping);

  prefs.putUChar(AutoSleepApp::SettingKey, 1);
  reboot();
  at(Minute - 2);
  pinLevels[BUTTON_PINS[RIGHT]] = LOW;
  at(Minute - 1);
  at(2 * Minute);
  assert(!AutoSleepApp::sleeping);
  pinLevels[BUTTON_PINS[RIGHT]] = HIGH;
  at(2 * Minute + 1);
  at(2 * Minute + 19);
  at(AutoSleepApp::lastActivity + Minute - 1);
  assert(!AutoSleepApp::sleeping);
  ConsoleLight::current.enabled = true;
  ConsoleLight::current.apply();
  at(AutoSleepApp::lastActivity + Minute);
  assert(AutoSleepApp::sleeping && !piezoHz && !rgbRed && !rgbGreen && !rgbBlue);
#ifdef MINICONSOLE_TFT114
  assert(pinLevels[ConsoleTFT114::BACKLIGHT] == LOW);
#endif

  reboot();
  changeScreen(DECORATIVE_SCREEN);
  at(4 * Minute);
  assert(!AutoSleepApp::sleeping);
  changeScreen(HOME);
  assert(BattleRadio::begin(BlockBattle::PACKET_SIZE));
  at(7 * Minute);
  assert(!AutoSleepApp::sleeping);
  BattleRadio::stop();
  at(8 * Minute - 1);
  assert(!AutoSleepApp::sleeping);
  at(8 * Minute);
  assert(AutoSleepApp::sleeping);

  reboot();
  menuItem = SNAKE;
  startGame(clockNow);
  const auto head = game.body[0];
  lastStep = Minute - 40;
  at(Minute);
  assert(AutoSleepApp::sleeping && checkpointAvailable && bootResumeGame == SNAKE);
  assert(SnakeGame::equal(checkpoint.snake.body[0], head));
  reboot(ESP_RST_DEEPSLEEP);
  assert(screen == CONTINUE_PROMPT && bootResumeGame == NO_BOOT_RESUME);
  pinLevels[BUTTON_PINS[A]] = LOW;
  at(1);
  at(1500);
  assert(screen == CONTINUE_PROMPT && !buttons[A].held);
  pinLevels[BUTTON_PINS[A]] = HIGH;
  at(1501);
  at(1500 + Minute);
  assert(AutoSleepApp::sleeping && bootResumeGame == SNAKE);
  reboot(ESP_RST_DEEPSLEEP);
  assert(screen == CONTINUE_PROMPT);
  at(0);
  tap(A);
  assert(screen == PLAYING && SnakeGame::equal(game.body[0], head));

  const uint32_t started = clockNow;
  Preferences::failNextWrite = true;
  at(started + Minute);
  assert(!AutoSleepApp::sleeping && screen == PLAYING);
  at(started + Minute + 1);
  assert(!AutoSleepApp::sleeping);

  reboot(ESP_RST_POWERON, UINT32_MAX - Minute / 2);
  changeScreen(HOME);
  at(Minute / 2 - 2);
  assert(!AutoSleepApp::sleeping);
  at(Minute / 2 - 1);
  assert(AutoSleepApp::sleeping);

  puts("Auto sleep: timer setting, persistence, Off, inactivity, wireless and lighting, checkpoint save/retry, wake input and clock wrap passed.");
}
