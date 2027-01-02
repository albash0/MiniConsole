#include "../MiniConsole.ino"
#include "../TFTButtonQueue.h"
#include <algorithm>
#include <cassert>
#include <cstdio>

static void waitFor(uint32_t ms) {
  clockNow += ms;
  loop();
}

static void tap(Key key) {
  pinLevels[BUTTON_PINS[key]] = LOW;
  waitFor(1);
  waitFor(18);
  pinLevels[BUTTON_PINS[key]] = HIGH;
  waitFor(1);
  waitFor(18);
}

static void reboot() {
  clockNow = 0;
  simulatedResetReason = ESP_RST_POWERON;
  prefs = {};
  BattleRadio::stop();
  setup();
}

static void libraryAndPower() {
  Preferences::flash.clear();
  reboot();
  assert(screen == HOME && menuItem == SNAKE);
  assert(TFTLibrary::atHome());
  static_assert(TFTLibrary::HomeCount == 3);
  assert(TFTLibrary::HomeShelves[0] == TFTLibrary::Recent &&
         TFTLibrary::HomeShelves[1] == TFTLibrary::Favorites &&
         TFTLibrary::HomeShelves[2] == TFTLibrary::Arcade);
  tap(B);
  assert(screen == SYSTEM_MENU);
  systemItem = SYSTEM_TOOLS;
  tap(A);
  assert(screen == TOOLS_SCREEN);
  tap(B);
  assert(screen == SYSTEM_MENU && systemItem == SYSTEM_TOOLS);
  tap(B);
  assert(screen == HOME && TFTLibrary::atHome());
  tap(UP); // Recently played wraps to Arcade, as in v5.2.
  tap(A);
  assert(TFTLibrary::shelf == TFTLibrary::Arcade && menuItem == SNAKE);
  tap(DOWN);
  assert(TFTLibrary::favorite(SNAKE));
  uint8_t entries[GAME_COUNT];
  const int arcadeCount = TFTLibrary::list(TFTLibrary::Arcade, entries);
  assert(std::find(entries, entries + arcadeCount, BLOCKS) == entries + arcadeCount);
  assert(std::find(entries, entries + arcadeCount, PONG) != entries + arcadeCount);
  const int allCount = TFTLibrary::list(TFTLibrary::All, entries);
  assert(std::find(entries, entries + allCount, BLOCKS) != entries + allCount);
  tap(B);
  assert(screen == SYSTEM_MENU);
  systemItem = SYSTEM_TETRIS;
  tap(A);
  assert(screen == BLOCKS_READY && TFTLibrary::shelf == TFTLibrary::All && menuItem == BLOCKS);
  tap(B);
  tap(UP);
  assert(screen == LIBRARY_CATALOG && TFTLibrary::choice == 2);
  tap(A);
  tap(A);
  assert(screen == NEW_READY && menuItem == SNAKE);
  reboot();
  assert(menuItem == SNAKE && TFTLibrary::favorite(SNAKE));
  assert(TFTLibrary::atHome());
  tap(DOWN);
  tap(A);
  assert(screen == HOME && TFTLibrary::shelf == TFTLibrary::Favorites);
  assert(menuItem == SNAKE);
  tap(DOWN);
  assert(TFTLibrary::atHome() && !TFTLibrary::favorite(SNAKE));
  assert(TFTLibrary::list(TFTLibrary::Recent, entries) == 2 && entries[0] == SNAKE && entries[1] == BLOCKS);
  prefs.remove("recentGames2");
  prefs.putUInt("recentGames", 0xfff10);
  TFTLibrary::load();
  TFTLibrary::record(PONG);
  assert(TFTLibrary::list(TFTLibrary::Recent, entries) == 3 && entries[0] == PONG && entries[2] == BLOCKS);
  const uint16_t enabled = visibleGames;
  visibleGames &= ~(1u << BLOCKS);
  assert(TFTLibrary::list(TFTLibrary::Recent, entries) == 2);
  visibleGames = enabled;
  assert(TFTLibrary::list(TFTLibrary::Multiplayer, entries) == 6 && entries[4] == PONG && entries[5] == FUSE_YARD);

  changeScreen(SETTINGS);
  settingItem = brightnessSettingItem();
  tap(LEFT);
  assert(TFTDisplayOptions::brightness == 90 && oled.brightness() == 90);
  prefs.putUChar(AutoSleepApp::SettingKey, 1);
  reboot();
  assert(TFTDisplayOptions::brightness == 90);
  waitFor(44000);
  assert(oled.brightness() == 90);
  waitFor(1000);
  assert(oled.brightness() == 30);
  tap(RIGHT);
  assert(oled.brightness() == 90);
  changeScreen(SYSTEM_MENU);
  systemItem = SYSTEM_SLEEP;
  tap(A);
  assert(AutoSleepApp::sleeping && oled.brightness() == 0);
  reboot();
  assert(TFTDisplayOptions::brightness == 90 && oled.brightness() == 90);
}

static void queuedInput() {
  TFTInput::Queue queue;
  TFTInput::Edge edge;
  // Both taps start and end between UI polls. Their release snapshots survive too.
  queue.sample((1 << A) | (1 << UP), 4);
  queue.sample(0, 5); // Bounce
  queue.sample((1 << A) | (1 << UP), 6);
  queue.sample((1 << A) | (1 << UP), 16);
  queue.sample(0, 18);
  queue.sample(0, 28);
  queue.sample(1 << B, 30);
  queue.sample(1 << B, 40);
  queue.sample(0, 42);
  queue.sample(0, 52);
  assert(queue.take(edge) && edge.held == ((1 << A) | (1 << UP)) && edge.at == 16);
  assert(queue.take(edge) && !edge.held);
  assert(queue.take(edge) && edge.held == (1 << B));
  assert(queue.take(edge) && !edge.held);
  assert(!queue.take(edge));
  for (uint32_t t = 100; t < 2000; t += 40) {
    queue.sample(1 << A, t);
    queue.sample(1 << A, t + 10);
    queue.sample(0, t + 20);
    queue.sample(0, t + 30);
  }
  uint8_t popped = 0;
  while (queue.take(edge)) ++popped;
  assert(popped == queue.Capacity && edge.held == queue.stable);
}

static void racingFeatures() {
  using namespace Switchback;
  using namespace SwitchbackApp;
  Challenge decoded;
  char sample[CodeLength + 1];
  writeCode({218424, CarId::Rally}, sample);
  assert(readCode(sample, decoded) && decoded.seed == 218424 && decoded.car == CarId::Rally);
  for (uint8_t i = 0; i < CodeLength; ++i) {
    const char original = sample[i];
    sample[i] = original == '0' ? '1' : '0';
    assert(!readCode(sample, decoded));
    sample[i] = original;
  }
  open(clockNow);
  selected = Challenges;
  tap(A);
  assert(page == ChallengeMenu);
  tap(DOWN);
  tap(A);
  tap(A);
  assert(page == ChallengeCode && invalidCode);
  for (uint8_t i = 0; i < CodeLength; ++i) code[i] = sample[i];
  pinLevels[BUTTON_PINS[A]] = LOW;
  waitFor(1);
  waitFor(18);
  waitFor(200);
  assert(page == ChallengeRun && !BattleRadio::running && endless.car.carId == CarId::Rally);
  assert(!endless.car.started);
  pinLevels[BUTTON_PINS[A]] = HIGH;
  waitFor(1);
  waitFor(18);
  EndlessRun other;
  other.reset(decoded.seed, decoded.car);
  for (int i = 0; i < EndlessRun::PointCount; ++i) assert(other.road[i].x == endless.road[i].x);
  endless.car.started = true;
  endless.remaining = 16;
  endless.distance = 540;
  waitFor(16);
  assert(endless.car.finished && challengeBest == 54);
  assert(prefs.getUInt(DistanceKey, 0) == 0);
  tap(B);
  assert(page == ChallengeCode);
  tap(A);
  assert(page == ChallengeRun && !endless.car.finished && challengeBest == 54);

  Ghost replay;
  Trial sampleLap;
  sampleLap.started = true;
  sampleLap.heading = 3.13f;
  for (uint32_t t = 0; t <= 51200; t += 16) {
    sampleLap.elapsed = t;
    sampleLap.car = {float(t / 128), 400};
    replay.record(sampleLap);
  }
  replay.lapMs = sampleLap.elapsed;
  replay.car = CarId::Rocket;
  assert(replay.interval == 512 && replay.valid(replay.size()));
  Trial ghostCar;
  assert(replay.view(40000, ghostCar) && std::fabs(ghostCar.car.x - 312.5f) < 1 && ghostCar.carId == CarId::Rocket);
  assert(!replay.view(51200, ghostCar));
  assert(!replay.valid(replay.size() - 1));

  trial = sampleLap;
  trial.courseId = CourseId::CliffRoad;
  trial.carId = CarId::Rocket;
  ghost = {};
  recording = replay;
  saveGhost();
  assert(newGhost);
  selectedCourse = CourseId::CliffRoad;
  ghost = {};
  loadGhost();
  assert(ghost.lapMs == 51200 && ghost.car == CarId::Rocket);
}

int main() {
  libraryAndPower();
  queuedInput();
  racingFeatures();
  std::puts("TFT library, backlight, dim/sleep, short input taps, share codes and ghost persistence passed.");
}
