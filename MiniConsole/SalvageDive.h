#pragma once
#include <stdint.h>
#include "PartyGames.h"

namespace SalvageDive {
constexpr uint8_t TAGS = 10, DEFAULT_TARGET = 7, MIN_TARGET = 3, MAX_TARGET = 9;
constexpr uint8_t MAX_PLAYERS = 5, DECK_SIZE = 43;
constexpr uint16_t WIN_SCORE = 200;
enum Card : uint8_t { None = 0, SonarPing = TAGS + 1, CutCable, HotCoil, CargoLink };
enum class Phase : uint8_t { Handoff, Playing, Banked, Bust, Results, Release };
constexpr uint16_t tagBit(uint8_t tag) { return 1u << (tag - 1); }
constexpr bool isTag(uint8_t card) { return card >= 1 && card <= TAGS; }
constexpr bool validTarget(uint8_t value) { return value >= MIN_TARGET && value <= MAX_TARGET; }
constexpr uint8_t bonus(uint8_t target) { return 4 + 2 * target; }
constexpr uint8_t copies(uint8_t tag) { return 1 + tag / 2; }

inline uint8_t countTags(uint16_t mask) {
  uint8_t count = 0;
  for (; mask; mask &= mask - 1) ++count;
  return count;
}

struct Game {
  uint16_t scores[MAX_PLAYERS]{}, tags = 0, pot = 0, dive = 1;
  uint32_t random = 1;
  uint8_t players = 1, player = 0, target = DEFAULT_TARGET;
  uint8_t deck[DECK_SIZE]{}, used = 0, deckSize = DECK_SIZE;
  uint8_t discard[CargoLink + 1]{}, hand[CargoLink + 1]{};
  uint8_t lastCard = None, lastGain = 0, cutTag = None;
  bool sonar = false, coil = false, bonusBanked = false;
  Phase phase = Phase::Handoff;

  void shuffle() {
    for (int i = deckSize - 1; i > 0; --i) {
      const uint8_t pick = PartyGames::randomStep(random) % (i + 1);
      const uint8_t value = deck[i];
      deck[i] = deck[pick];
      deck[pick] = value;
    }
    used = 0;
  }

  void begin(uint8_t count, uint8_t goal, uint32_t seed) {
    *this = Game{};
    if (count >= 1 && count <= MAX_PLAYERS) players = count;
    if (validTarget(goal)) target = goal;
    random = seed ? seed : 1;
    uint8_t at = 0;
    for (uint8_t tag = 1; tag <= TAGS; ++tag)
      for (uint8_t i = 0; i < copies(tag); ++i) deck[at++] = tag;
    for (uint8_t special = SonarPing; special <= CargoLink; ++special)
      for (uint8_t i = 0; i < 2; ++i) deck[at++] = special;
    shuffle();
  }

  bool refill() {
    if (used < deckSize) return true;
    deckSize = 0;
    for (uint8_t card = 1; card <= CargoLink; ++card) {
      for (uint8_t n = 0; n < discard[card]; ++n) deck[deckSize++] = card;
      discard[card] = 0;
    }
    shuffle();
    return deckSize != 0;
  }

  void discardHand() {
    for (uint8_t card = 1; card <= CargoLink; ++card) {
      discard[card] += hand[card];
      hand[card] = 0;
    }
  }

  bool startDive() {
    if (phase != Phase::Handoff) return false;
    lastCard = lastGain = cutTag = 0;
    tags = pot = 0;
    sonar = coil = bonusBanked = false;
    refill();
    phase = Phase::Playing;
    return true;
  }

  uint8_t unique() const { return countTags(tags); }
  uint8_t peek() const { return phase == Phase::Playing && sonar && used < deckSize ? deck[used] : uint8_t(None); }
  uint8_t risk() const {
    unsigned danger = 0, available = 0;
    if (used < deckSize) {
      for (uint8_t i = used; i < deckSize; ++i) {
        ++available;
        if (isTag(deck[i]) && (tags & tagBit(deck[i]))) ++danger;
      }
    } else {
      for (uint8_t card = 1; card <= CargoLink; ++card) {
        available += discard[card];
        if (isTag(card) && (tags & tagBit(card))) danger += discard[card];
      }
    }
    return available ? (danger * 100 + available / 2) / available : 0;
  }

  bool hit() {
    if (phase != Phase::Playing) return false;
    if (!refill()) return stay();
    lastCard = deck[used++];
    ++hand[lastCard];
    lastGain = cutTag = 0;
    sonar = false;
    if (isTag(lastCard)) {
      const uint16_t bit = tagBit(lastCard);
      if (tags & bit) { pot = 0; phase = Phase::Bust; discardHand(); return true; }
      tags |= bit;
      lastGain = lastCard * (coil && (lastCard & 1) ? 2 : 1);
      coil = false;
      if (unique() >= target) {
        bonusBanked = true;
        lastGain += bonus(target);
      }
    } else if (lastCard == SonarPing) {
      sonar = true;
    } else if (lastCard == CutCable && tags) {
      phase = Phase::Release;
    } else if (lastCard == HotCoil) {
      coil = true;
    } else if (lastCard == CargoLink) {
      lastGain = 3 * countTags(tags & (tags >> 1));
    }
    pot += lastGain;
    if (bonusBanked) stay();
    return true;
  }

  bool release(uint8_t tag) {
    if (phase != Phase::Release || (tag && (!isTag(tag) || !(tags & tagBit(tag))))) return false;
    if (tag) tags &= ~tagBit(tag);
    cutTag = tag;
    phase = Phase::Playing;
    return true;
  }

  bool stay() {
    if (phase != Phase::Playing) return false;
    const unsigned total = unsigned(scores[player]) + pot;
    scores[player] = total > 65535 ? 65535 : total;
    phase = Phase::Banked;
    discardHand();
    return true;
  }

  bool advance() {
    if (phase != Phase::Banked && phase != Phase::Bust) return false;
    if (player + 1 < players) ++player;
    else {
      for (uint8_t i = 0; i < players; ++i)
        if (scores[i] >= WIN_SCORE) { phase = Phase::Results; return true; }
      if (dive < 65535) ++dive;
      player = 0;
    }
    phase = Phase::Handoff;
    return true;
  }

  uint8_t winners() const {
    uint16_t best = 0;
    uint8_t mask = 0;
    for (uint8_t i = 0; i < players; ++i) {
      if (scores[i] > best) { best = scores[i]; mask = 0; }
      if (scores[i] == best) mask |= 1 << i;
    }
    return mask;
  }
};
}
