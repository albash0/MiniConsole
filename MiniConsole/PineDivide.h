#pragma once
#include <stdint.h>

namespace PineDivide {
constexpr uint8_t SaveId = 12, LegCount = 5, MaxFood = 120, MaxGear = 9;
enum Stage : uint8_t { Fork, OnTrail, Encounter, Arrived, Stranded, Market, River, Hunting, Crew };
enum Weather : uint8_t { Clear, Rain, Heat, Frost };
enum Action : uint8_t { Travel, Push, Camp, Forage, Repair, Hunt, CheckCrew, Rationing, ActionCount };
enum Ending : uint8_t { None, Exhausted, BrokenWagon, SnowedIn };

struct Route {
  const char *name;
  uint8_t miles, grade, forage;
  bool exposed;
};
struct Leg {
  const char *name;
  Route routes[2];
};
constexpr Leg Legs[] = {
  {"Cinder Plain", {{"Ash Cut", 43, 2, 1, true}, {"Creek Trace", 54, 0, 3, false}}},
  {"Juniper Fork", {{"Wind Shelf", 46, 3, 1, true}, {"Orchard Road", 55, 0, 2, false}}},
  {"Slate Narrows", {{"Quarry Track", 49, 2, 1, true}, {"Willow Bend", 62, 1, 3, false}}},
  {"Lantern Ridge", {{"Rope Grade", 43, 3, 1, true}, {"Lantern Vale", 56, 1, 2, false}}},
  {"Pine Divide", {{"Slate Steps", 47, 3, 1, true}, {"Pine Hollow", 57, 1, 3, false}}},
};
struct Choice {
  const char *name, *detail;
  int8_t food, stamina, wagon, gear;
};
struct Scene {
  const char *title, *caption;
  Choice choices[2];
};
constexpr Scene Scenes[] = {
  {"Loose cargo", "A rope gives way.", {
    {"Lash the crates", "-1 kit", 0, 0, 0, -1},
    {"Drag the load", "-10 wagon", 0, 0, -10, 0}}},
  {"Waystation", "A keeper offers help.", {
    {"Trade a spare", "+15 food, -1 kit", 15, 0, 0, -1},
    {"Rest on the porch", "+6 rest", 0, 6, 0, 0}}},
  {"Fallen cedar", "A trunk blocks the path.", {
    {"Clear the track", "-14 rest", 0, -14, 0, 0},
    {"Ride the ditch", "-14 wagon", 0, 0, -14, 0}}},
  {"Old tool cache", "An iron box is wedged.", {
    {"Pry it loose", "+2 kits, -10 rest", 0, -10, 0, 2},
    {"Walk on", "Keep your energy", 0, 0, 0, 0}}},
  {"Cold spring", "A basin holds clean water.", {
    {"Fill the casks", "+12 rest, -5 wagon", 0, 12, -5, 0},
    {"Rest by the bank", "+5 rest", 0, 5, 0, 0}}},
  {"Patch of nuts", "Dry nuts line the bank.", {
    {"Fill a sack", "+14 food, -9 rest", 14, -9, 0, 0},
    {"Gather a handful", "+5 food", 5, 0, 0, 0}}},
  {"Traveling smith", "A forge glows by the road.", {
    {"Trade provisions", "-11 food, +27 wagon", -11, 0, 27, 0},
    {"Borrow a file", "+7 wagon", 0, 0, 7, 0}}},
};
constexpr uint8_t SceneCount = sizeof(Scenes) / sizeof(*Scenes);
constexpr const char *WeatherNames[] = {"Clear", "Rain", "Heat", "Frost"};
constexpr const char *ActionNames[] = {"Travel", "Push", "Camp", "Forage", "Repair", "Hunt", "Travelers", "Rations"};
constexpr const char *CrewNames[] = {"Jun", "Mara", "Ari", "Kit"};
constexpr const char *Conditions[] = {"Well", "Fever", "Chill", "Strain", "Lost"};
constexpr const char *RationNames[] = {"Tight", "Regular", "Hearty"};
constexpr const char *ShopNames[] = {"Food +20", "Repair kit +1", "Ammo +6", "Medicine +1", "Leave"};
constexpr uint8_t ShopPrices[] = {8, 14, 9, 12, 0};
constexpr const char *EndReasons[] = {"Reached Alder Basin", "Crew exhausted", "Wagon broke apart", "Snow closed the pass"};

struct Journey {
  uint32_t rng = 1;
  uint16_t miles = 0;
  uint8_t difficulty = 1, day = 0, leg = 0, route = 0, remaining = 0;
  uint8_t food = 76, stamina = 100, wagon = 100, gear = 4;
  uint8_t forageLeft = 0, travelDays = 0, event = SceneCount;
  Weather weather = Clear;
  Stage stage = Fork;
  Ending ending = None;
  uint8_t health[4] = {100, 100, 100, 100}, condition[4]{};
  uint8_t money = 32, ammo = 6, medicine = 1, rations = 1;
  uint8_t huntTarget = 50, huntShots = 0, huntFood = 0;

  uint8_t survivors() const {
    uint8_t total = 0;
    for (uint8_t life : health) if (life) ++total;
    return total;
  }

  uint8_t foodCost(bool pushing = false) const {
    const int people = survivors();
    return (rations == 0 ? (people + 1) / 2 : people + (rations == 2 ? 2 : 0)) + (pushing ? 2 : 0);
  }

  void injure(uint8_t who, uint8_t damage) {
    if (!health[who]) return;
    health[who] = adjusted(health[who], -damage);
    if (!health[who]) condition[who] = 4;
  }

  void finishLeg() {
    if (leg + 1 == LegCount) stage = Arrived;
    else {
      ++leg;
      stage = (leg == 2 || leg == 4) ? Market : Fork;
    }
  }

  void endDay(bool pushing, bool rest) {
    ++day;
    const uint8_t cost = foodCost(pushing);
    const uint8_t shortage = food < cost ? cost - food : 0;
    food = adjusted(food, -cost, MaxFood);
    stamina = adjusted(stamina, -shortage * 4 + (rations == 2 ? 3 : 0));
    for (uint8_t i = 0; i < 4; ++i) {
      if (!health[i]) continue;
      int damage = shortage * 3 + (rations == 0 ? 2 : 0) + (stamina < 25 ? 2 : 0);
      if (condition[i]) damage += rest ? 1 : 3;
      health[i] = adjusted(health[i], (rest ? 7 : 0) - damage);
      if (!health[i]) condition[i] = 4;
      else if (condition[i] && rest && random() % 5 == 0) condition[i] = 0;
    }
    if (!rest && random() % 100 < 12 + difficulty * 3) {
      const uint8_t who = random() % 4;
      if (health[who] && !condition[who]) condition[who] = 1 + random() % 3;
    }
    resolveEnd();
  }

  bool buy(uint8_t item) {
    if (stage != Market || item > 4) return false;
    if (item == 4) { stage = Fork; return true; }
    if (money < ShopPrices[item] || (item == 0 && food > MaxFood - 20) ||
        (item == 1 && gear == MaxGear) || (item == 2 && ammo > 54) || (item == 3 && medicine == 9)) return false;
    money -= ShopPrices[item];
    if (item == 0) food += 20;
    if (item == 1) ++gear;
    if (item == 2) ammo += 6;
    if (item == 3) ++medicine;
    return true;
  }

  bool treat(uint8_t who) {
    if (stage != Crew || who > 3 || !medicine || !health[who] ||
        (health[who] == 100 && !condition[who])) return false;
    --medicine;
    condition[who] = 0;
    health[who] = adjusted(health[who], 25);
    return true;
  }

  bool cross(uint8_t method) {
    if (stage != River || method > 2 || (method == 1 && money < 14) || (method == 2 && !gear)) return false;
    if (method == 1) money -= 14;
    if (method == 2) --gear;
    endDay(false, false);
    if (stage == Stranded) return true;
    if (method != 1) {
      wagon = adjusted(wagon, -(method == 2 ? 4 : 7 + int(random() % 9)));
      if (method == 0 && random() % 100 < (weather == Rain ? 55u : 25u)) {
        food = adjusted(food, -12, MaxFood);
        injure(random() % 4, 18);
      }
    }
    stamina = adjusted(stamina, method == 1 ? 5 : -6);
    resolveEnd();
    if (stage != Stranded) finishLeg();
    return true;
  }

  bool shoot(uint8_t position) {
    if (stage != Hunting || !ammo || !huntShots) return false;
    --ammo; --huntShots;
    const int error = position > huntTarget ? position - huntTarget : huntTarget - position;
    const int foodFound = error <= 9 ? (error <= 3 ? 20 : 12) : 0;
    food = adjusted(food, foodFound, MaxFood);
    huntFood += foodFound;
    huntTarget = 15 + random() % 71;
    if (!ammo || !huntShots) stage = OnTrail;
    return true;
  }


  uint8_t limit() const { return difficulty == 0 ? 45 : difficulty == 1 ? 37 : 32; }
  const Route &road() const { return Legs[leg].routes[route]; }

  uint32_t random() {
    rng ^= rng << 13;
    rng ^= rng >> 17;
    rng ^= rng << 5;
    return rng;
  }

  void reset(uint32_t seed, uint8_t level) {
    *this = Journey{};
    rng = seed ? seed : 1;
    difficulty = level;
    food = level == 0 ? 96 : level == 1 ? 76 : 65;
    gear = level == 0 ? 4 : level == 1 ? 3 : 2;
    money = level == 0 ? 65 : level == 1 ? 50 : 38;
    stage = Market;
  }

  static uint8_t adjusted(uint8_t value, int delta, int cap = 100) {
    const int amount = value + delta;
    return amount < 0 ? 0 : amount > cap ? cap : amount;
  }

  bool chooseRoute(uint8_t choice) {
    if (stage != Fork || choice > 1) return false;
    route = choice;
    remaining = road().miles;
    forageLeft = road().forage;
    travelDays = 0;
    event = SceneCount;
    stage = OnTrail;
    return true;
  }

  uint8_t distance(bool pushing) const {
    int amount = (pushing ? 21 : 15) - road().grade;
    if (weather == Rain) amount -= 3;
    if (weather == Frost) amount -= 2;
    if (stamina < 25) amount -= 3;
    amount -= 4 - survivors();
    if (wagon < 25) amount -= 2;
    return amount > remaining ? remaining : uint8_t(amount);
  }

  uint8_t fatigue(bool pushing) const {
    return (pushing ? 11 : 4) + (road().exposed && (weather == Frost || weather == Heat) ? 4 : 0);
  }

  uint8_t wear(bool pushing) const {
    return road().grade + (pushing ? 5 : 0) + (weather == Rain ? 2 : 0);
  }

  void resolveEnd() {
    if (!stamina || !survivors()) ending = Exhausted;
    else if (!wagon) ending = BrokenWagon;
    else if (day >= limit() && stage != Arrived &&
             !(stage == OnTrail && leg + 1 == LegCount && remaining == 0)) ending = SnowedIn;
    if (ending != None) stage = Stranded;
  }

  void nextWeather() {
    const auto roll = random() % 100;
    weather = roll < 17 ? Rain : roll < 29 && leg < 3 ? Heat :
      roll < (leg >= 3 ? 41u : 32u) ? Frost : Clear;
  }

  bool canAct(Action action) const {
    if (stage != OnTrail || action >= ActionCount) return false;
    if (action == Hunt) return ammo != 0;
    if (action == Forage) return forageLeft != 0;
    if (action == Repair) return gear != 0 && wagon < 100;
    return true;
  }

  bool act(Action action) {
    if (!canAct(action)) return false;
    if (action == CheckCrew) { stage = Crew; return true; }
    if (action == Rationing) { rations = (rations + 1) % 3; return true; }
    const bool traveling = action == Travel || action == Push;
    const bool pushing = action == Push;
    if (traveling) {
      const uint8_t advance = distance(pushing);
      remaining -= advance;
      miles += advance;
      stamina = adjusted(stamina, -fatigue(pushing));
      wagon = adjusted(wagon, -wear(pushing));
      ++travelDays;
    } else if (action == Camp) {
      stamina = adjusted(stamina, 28);
    } else if (action == Forage) {
      --forageLeft;
      food = adjusted(food, (road().exposed ? 13 : 18) + int(random() % 6), MaxFood);
      stamina = adjusted(stamina, -3);
    } else if (action == Repair) {
      --gear;
      wagon = adjusted(wagon, 36);
    }
    endDay(pushing, action == Camp);
    if (stage == Stranded) return true;
    if (action == Hunt) {
      huntTarget = 15 + random() % 71;
      huntShots = 3;
      huntFood = 0;
      stage = Hunting;
    } else if (traveling && remaining == 0) {
      if (leg == 1 || leg == 3) stage = River;
      else finishLeg();
    }
    if (stage == OnTrail && traveling && event == SceneCount &&
        ((travelDays >= 2 && random() % 3 == 0) || travelDays >= 4)) {
      event = uint8_t(random() % SceneCount);
      stage = Encounter;
    }
    if (stage != Arrived) nextWeather();
    return true;
  }

  bool canChoose(uint8_t selection) const {
    if (stage != Encounter || selection > 1) return false;
    const Choice &option = Scenes[event].choices[selection];
    return int(gear) + option.gear >= 0 && int(food) + option.food >= 0;
  }

  bool chooseEvent(uint8_t selection) {
    if (!canChoose(selection)) return false;
    const Choice &option = Scenes[event].choices[selection];
    food = adjusted(food, option.food, MaxFood);
    stamina = adjusted(stamina, option.stamina);
    wagon = adjusted(wagon, option.wagon);
    gear = adjusted(gear, option.gear, MaxGear);
    stage = OnTrail;
    resolveEnd();
    return true;
  }

  bool valid() const {
    if (!rng || difficulty > 2 || day >= limit() || leg >= LegCount || route > 1 || miles > 320 ||
        food > MaxFood || !stamina || stamina > 100 || !wagon || wagon > 100 || gear > MaxGear ||
        (stage == Arrived || stage == Stranded || stage > Crew) || weather > Frost || event > SceneCount || travelDays > day || forageLeft > 3) return false;
    if (money > 250 || ammo > 60 || medicine > 9 || rations > 2 || huntTarget > 100 || huntShots > 3 ||
        huntFood > 60 || !survivors()) return false;
    for (uint8_t i = 0; i < 4; ++i)
      if (health[i] > 100 || condition[i] > 4 || (!health[i] && condition[i] != 4) ||
          (health[i] && condition[i] == 4)) return false;
    if (stage == Fork || stage == Market) return remaining == 0;
    if (stage == River) return remaining == 0 && (leg == 1 || leg == 3);
    if (stage == Hunting && (!ammo || !huntShots)) return false;
    return remaining > 0 && remaining <= road().miles && forageLeft <= road().forage &&
      (stage != Encounter || event < SceneCount);
  }
};
}
