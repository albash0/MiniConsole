#pragma once

namespace PineController {
uint8_t huntPosition(uint32_t now) {
  const uint16_t cycle = ((now - pineHuntAt) / 12) % 200;
  return cycle > 100 ? 200 - cycle : cycle;
}

bool handle(uint32_t now) {
  using namespace PineDivide;
  if (screen == NEW_PAUSED) {
    if (buttons[B].pressed) changeScreen(HOME);
    else if (buttons[A].pressed) { pineHuntAt = now; changeScreen(NEW_PLAYING); }
    return true;
  }
  if (screen == NEW_OVER) {
    if (buttons[B].pressed) changeScreen(HOME);
    else if (buttons[A].pressed) startSelectedGame(now);
    return true;
  }
  if (screen != NEW_PLAYING) return false;
  if (buttons[B].pressed) {
    if (pine.stage == Crew || pine.stage == Hunting) {
      pine.stage = OnTrail;
      pineChoice = 0;
    } else {
      changeScreen(NEW_PAUSED);
      saveCheckpoint(now);
    }
    return true;
  }
  int count = 2;
  if (pine.stage == OnTrail) count = ActionCount;
  if (pine.stage == Market) count = 5;
  if (pine.stage == River) count = 3;
  if (pine.stage == Crew) count = 4;
  const int move = int(buttons[DOWN].pressed || buttons[RIGHT].pressed) -
    int(buttons[UP].pressed || buttons[LEFT].pressed);
  if (move && pine.stage != Hunting) {
    pineChoice = (pineChoice + count + move) % count;
    pineUnavailable = false;
  }
  if (!buttons[A].pressed) return true;
  const auto previous = pine.stage;
  if (previous == Fork) pineUnavailable = !pine.chooseRoute(pineChoice);
  else if (previous == Encounter) pineUnavailable = !pine.chooseEvent(pineChoice);
  else if (previous == Market) pineUnavailable = !pine.buy(pineChoice);
  else if (previous == River) pineUnavailable = !pine.cross(pineChoice);
  else if (previous == Crew) pineUnavailable = !pine.treat(pineChoice);
  else if (previous == Hunting) {
    const uint8_t priorFood = pine.huntFood;
    pineUnavailable = !pine.shoot(huntPosition(now));
    playSound(pine.huntFood > priorFood ? Sound::Pickup : Sound::Shot, now);
  } else pineUnavailable = !pine.act(Action(pineChoice));
  if (pine.stage == Hunting && previous != Hunting) pineHuntAt = now;
  if (pine.stage == Arrived || pine.stage == Stranded) {
    clearCheckpoint();
    changeScreen(NEW_OVER);
    playSound(pine.stage == Arrived ? Sound::Win : Sound::GameOver, now);
  } else if (pine.stage != previous) pineChoice = 0;
  return true;
}
}
