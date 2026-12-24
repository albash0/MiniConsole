#include "../SalvageDive.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>

using namespace SalvageDive;

static Game scripted(std::initializer_list<uint8_t> cards, uint8_t target = DEFAULT_TARGET) {
  Game game;
  game.begin(1, target, 81);
  assert(game.startDive());
  uint8_t i = 0;
  for (auto card : cards) game.deck[i++] = card;
  return game;
}

static void conserved(const Game &game) {
  uint8_t counts[CargoLink + 1]{};
  for (uint8_t i = game.used; i < game.deckSize; ++i) ++counts[game.deck[i]];
  for (uint8_t card = 1; card <= CargoLink; ++card) {
    counts[card] += game.discard[card] + game.hand[card];
    assert(counts[card] == (isTag(card) ? copies(card) : 2));
  }
}

int main() {
  Game game;
  game.begin(1, 255, 0);
  assert(game.target == DEFAULT_TARGET && game.startDive());
  conserved(game);
  for (uint8_t target = MIN_TARGET; target <= MAX_TARGET; ++target) {
    game = scripted({1,2,3,4,5,6,7,8,9}, target);
    for (int i = 0; i < target; ++i) assert(game.hit());
    assert(game.phase == Phase::Banked && game.bonusBanked);
    assert(game.scores[0] == target * (target + 1) / 2 + bonus(target));
  }
  game = scripted({2,6,2});
  assert(game.hit() && game.hit() && game.pot == 8);
  assert(game.hit() && game.phase == Phase::Bust && !game.pot);
  game = scripted({2,SonarPing,2});
  assert(game.hit() && game.hit() && game.peek() == 2);
  game = scripted({2,6,CutCable,6});
  assert(game.hit() && game.hit() && game.hit() && game.phase == Phase::Release);
  assert(!game.hit() && !game.release(5) && game.release(6) && game.unique() == 1);
  assert(game.hit() && game.pot == 14);
  game = scripted({HotCoil,3,5,CargoLink});
  for (int i = 0; i < 4; ++i) assert(game.hit());
  assert(game.pot == 11);
  game = scripted({2,3,4,CargoLink});
  for (int i = 0; i < 4; ++i) assert(game.hit());
  assert(game.pot == 15);

  // Every card remains accounted for across reshuffles, turns and long matches.
  bool reshuffled = false;
  for (uint32_t seed = 1; seed <= 150; ++seed) {
    game.begin(5, 7, seed);
    unsigned turns = 0;
    while (game.phase != Phase::Results && turns++ < 4000) {
      assert(game.startDive());
      uint8_t previousUsed = game.used;
      for (unsigned draws = 0; game.phase == Phase::Playing || game.phase == Phase::Release; ++draws) {
        assert(draws < 200);
        conserved(game);
        if (game.phase == Phase::Release) { assert(game.release(0)); continue; }
        if (game.unique() >= 4) assert(game.stay());
        else assert(game.hit());
        if (game.used < previousUsed) reshuffled = true;
        previousUsed = game.used;
      }
      conserved(game);
      const uint8_t consumed = game.used;
      const uint8_t priorSize = game.deckSize;
      assert(game.advance());
      if (game.phase != Phase::Results && consumed < priorSize) assert(game.used == consumed);
    }
    assert(game.phase == Phase::Results && game.scores[game.player] < 65535);
    assert(game.dive > 3);
    const uint8_t winner = __builtin_ctz(game.winners());
    assert(game.scores[winner] >= WIN_SCORE);
  }
  assert(reshuffled);

  // Everyone gets their final turn when a player crosses the score goal.
  game.begin(2, 7, 1);
  assert(game.startDive());
  game.pot = 205;
  assert(game.stay() && game.advance() && game.phase == Phase::Handoff && game.player == 1);
  assert(game.startDive());
  game.pot = 210;
  assert(game.stay() && game.advance() && game.phase == Phase::Results && game.winners() == 2);
  puts("Flip 7: persistent weighted deck, reshuffle conservation, 200-point matches, chosen release and fair final rounds passed.");
}
