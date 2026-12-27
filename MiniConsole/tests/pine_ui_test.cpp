#include "../MiniConsole.ino"
#include <cassert>

void checkJourney() {
  using namespace PineDivide;
  int wins = 0, losses = 0;
  bool sawEncounter = false;
  for (uint32_t seed = 1; seed <= 80; ++seed) {
    Journey g;
    g.reset(seed, 2);
    for (int step = 0; g.stage != Arrived && g.stage != Stranded && step < 150; ++step) {
      assert(g.valid());
      if (g.stage == Market) {
        if (g.food < 55 && g.money >= 8) g.buy(0);
        else if (g.gear < 2 && g.money >= 14) g.buy(1);
        else assert(g.buy(4));
      } else if (g.stage == River) {
        assert(g.cross(g.money >= 14 ? 1 : g.gear ? 2 : 0));
      } else if (g.stage == Fork) {
        assert(!g.act(Travel));
        assert(g.chooseRoute(seed & 1));
      } else if (g.stage == Encounter) {
        sawEncounter = true;
        if (!g.chooseEvent(0)) assert(g.chooseEvent(1));
      } else if (g.food < 10 && g.forageLeft) assert(g.act(Forage));
      else if (g.stamina < 31) assert(g.act(Camp));
      else if (g.wagon < 26 && g.gear) assert(g.act(Repair));
      else if (g.stamina > 62 && g.wagon > 45 && g.remaining >= 16 && g.food > 13) assert(g.act(Push));
      else assert(g.act(Travel));
    }
    assert(g.stage == Arrived || g.stage == Stranded);
    if (g.stage == Arrived) ++wins;
    else ++losses;
  }
  assert(wins && sawEncounter);

  Journey g;
  g.reset(42, 1);
  assert(g.buy(4) && g.chooseRoute(0));
  g.food = 0;
  g.gear = 0;
  g.event = 1;
  g.stage = Encounter;
  assert(!g.chooseEvent(0) && g.chooseEvent(1));
  assert(!g.act(Repair) && g.day == 0);
  g.day = g.limit() - 1;
  assert(g.act(Camp) && g.stage == Stranded && g.ending == SnowedIn);

  g.reset(2, 1);
  assert(g.buy(2) && g.ammo == 12);
  assert(g.buy(4) && g.chooseRoute(0) && g.act(Hunt) && g.stage == Hunting);
  const uint8_t food = g.food;
  assert(g.shoot(g.huntTarget) && g.food > food && g.huntShots == 2);
  assert(g.shoot(0) && g.shoot(g.huntTarget) && g.stage == OnTrail && g.huntShots == 0);
  g.health[1] = 50; g.condition[1] = 1;
  assert(g.act(CheckCrew) && g.treat(1) && g.health[1] == 75 && !g.condition[1]);
  g.stage = OnTrail;
  g.leg = 1; g.remaining = 0; g.stage = River; g.money = 0; g.gear = 0;
  assert(!g.cross(1) && !g.cross(2) && g.cross(0));
  assert(g.stage == Market && g.leg == 2 && g.valid());
}

void checkSaveCompatibility() {
  using namespace PineDivide;
  SuspendState state{};
  state.gameId = SaveId; state.difficulty = 1;
  state.pine.reset(14, 1);
  uint8_t data[SuspendSave::CAPACITY]{};
  for (Stage stage : {Market, Fork, OnTrail, Encounter, River, Crew, Hunting}) {
    auto &g = state.pine;
    g.reset(14, 1);
    if (stage != Market) { assert(g.buy(4)); }
    if (stage == OnTrail || stage == Encounter || stage == Crew || stage == Hunting) assert(g.chooseRoute(0));
    if (stage == Encounter) { g.event = 3; g.stage = Encounter; }
    if (stage == River) { g.leg = 1; g.remaining = 0; g.stage = River; }
    if (stage == Crew) g.stage = Crew;
    if (stage == Hunting) { g.stage = Hunting; g.huntShots = 3; }
    g.health[1] = 44; g.condition[1] = 2; g.ammo = 9; g.money = 27;
    const size_t bytes = SuspendSave::encode(state, data);
    SuspendState loaded{};
    assert(bytes && SuspendSave::decode(data, bytes, loaded));
    assert(loaded.pine.stage == stage && loaded.pine.health[1] == 44 && loaded.pine.condition[1] == 2);
    assert(loaded.pine.ammo == 9 && loaded.pine.money == 27);
    data[bytes-1] ^= 1;
    assert(!SuspendSave::decode(data, bytes, loaded));
  }
  // A v4.5 journey has no party/inventory extension after the original fields.
  state.pine.reset(7, 1);
  assert(state.pine.buy(4) && state.pine.chooseRoute(0));
  size_t bytes = SuspendSave::encode(state, data) - 16;
  data[8] = (bytes - SuspendSave::HEADER) & 255;
  data[9] = (bytes - SuspendSave::HEADER) >> 8;
  SuspendSave::Writer writer{data, bytes};
  writer.pos = 12; writer.u32(SuspendSave::checksum(data, bytes));
  SuspendState loaded{};
  assert(SuspendSave::decode(data, bytes, loaded));
  assert(loaded.pine.survivors() == 4 && loaded.pine.ammo == 6 && loaded.pine.medicine == 1);
}

void press(Key key, uint32_t now) {
  clockNow = now;
  for (auto &button : buttons) button = {};
  buttons[key].pressed = true;
  handleInput(now);
}

void reboot() {
  screen = HOME;
  menuItem = SNAKE;
  pine = {};
  prefs = {};
  setup();
}

int main() {
  checkJourney();
  checkSaveCompatibility();
  Preferences::flash.clear();
  reboot();
#ifdef MINICONSOLE_TFT114
  TFTLibrary::shelf = TFTLibrary::Arcade;
#endif
  menuItem = nextVisibleGame(PINE_DIVIDE, 1);
  press(LEFT, 100);
  assert(menuItem == PINE_DIVIDE);
  press(A, 150); assert(screen == NEW_READY);
  render(160);
  press(A, 200); assert(screen == NEW_PLAYING && pine.stage == PineDivide::Market);
  for (int i = 0; i < 4; ++i) press(DOWN, 210 + i * 5);
  press(A, 240); assert(pine.stage == PineDivide::Fork);
  press(DOWN, 250);
  press(A, 300); assert(pine.stage == PineDivide::OnTrail && pine.route == 1);
  render(350);
  press(A, 400); assert(pine.day == 1);
  pine.health[1] = 62; pine.condition[1] = 2; pine.ammo = 9;
  press(B, 450); assert(screen == NEW_PAUSED && pauseSaved);
  const auto before = Preferences::flash.at("miniconsole/suspend");
  render(460);
  reboot();
  assert(screen == CONTINUE_PROMPT && menuItem == PINE_DIVIDE);
  press(A, 500);
  assert(screen == NEW_PLAYING && pine.day == 1 && pine.route == 1);
  assert(pine.health[1] == 62 && pine.condition[1] == 2 && pine.ammo == 9);
  uint8_t bytes[SuspendSave::CAPACITY];
  assert(SuspendSave::encode(checkpoint, bytes) == before.size());
  assert(memcmp(bytes, before.data(), before.size()) == 0);
  press(B, 550);
  press(B, 600);
  reboot();
  assert(screen == HOME && checkpointAvailable);
#ifdef MINICONSOLE_TFT114
  TFTLibrary::shelf = TFTLibrary::Arcade;
#endif
  menuItem = nextVisibleGame(PINE_DIVIDE, 1);
  press(LEFT, 650);
  press(A, 700);
  assert(screen == NEW_READY);
  puts("Oregon Trail: survival balance, encounters, TFT/OLED UI, checkpoint round trip and boot resume passed.");
}
