#pragma once

static_assert(PocketCrown::PACKET_SIZE == BattleRadio::MAX_PACKET, "Crown packets must reach the radio mailbox");

PocketCrown::Session crown;
bool crownChoosing = true, crownHost = true, crownRadioError = false;
uint32_t crownSentAt = 0, crownLeftAt = 0;

#if defined(MINICONSOLE_USB_BENCH) && !defined(MINICONSOLE_HOST_TEST)
void crownBenchStatus() {
  Serial.printf("CROWN choosing=%u phase=%u host=%u room=%lu players=%u local=%u ready=%u name=%s roster=%s|%s|%s|%s|%s\n",
                crownChoosing, crown.phase, crown.host, (unsigned long)crown.room, crown.players(), crown.local,
                crown.readyMask, consoleName, crown.seats[0].name, crown.seats[1].name,
                crown.seats[2].name, crown.seats[3].name, crown.seats[4].name);
}
#endif

void openCrown() {
  BattleRadio::stop();
  battleMode = false;
  crown = PocketCrown::Session{};
  crownChoosing = true;
  crownRadioError = false;
  changeScreen(CROWN_ROOM);
}

void closeCrown() {
  BattleRadio::stop();
  changeScreen(HOME);
}

void handleCrownInput(uint32_t now) {
  using namespace PocketCrown;
  if (crownChoosing) {
    if (buttons[B].pressed) { closeCrown(); return; }
    if (buttons[LEFT].pressed || buttons[RIGHT].pressed) crownHost = !crownHost;
    if (buttons[A].pressed) {
      crownRadioError = !BattleRadio::begin();
      if (!crownRadioError) {
        crown.open(crownHost, esp_random(), consoleName, now);
        crownChoosing = false;
        crownSentAt = now - 125;
      }
    }
    return;
  }
  if (crown.leaving) return;
  bool back = crown.phase == Playing ? buttons[B].held && now - buttons[B].heldAt >= 650 : buttons[B].pressed;
  if (back) {
    if (!crown.room || crown.phase == Closed) { closeCrown(); return; }
    crown.leaving = true;
    if (crown.host) crown.phase = Closed;
    crownLeftAt = now;
    crownSentAt = now - 125;
    return;
  }
  if (buttons[A].pressed) crown.toggleReady();
  if (crown.local < PLAYERS) {
    crown.held[crown.local] = (buttons[UP].held ? Up : 0) | (buttons[RIGHT].held ? Right : 0) |
                            (buttons[DOWN].held ? Down : 0) | (buttons[LEFT].held ? Left : 0);
  }
}

void serviceCrown(uint32_t now) {
  using namespace PocketCrown;
  if (screen != CROWN_ROOM || crownChoosing) return;
  Phase oldPhase = crown.phase;
  uint8_t oldCarrier = crown.arena.carrier;
  BattleRadio::Message message;
  while (BattleRadio::poll(message)) crown.receive(message.mac, message.data, message.length, now);
  if (!crown.leaving) crown.update(now);
  if (oldPhase != crown.phase && crown.phase == Playing) playSound(Sound::Start, now);
  else if (oldPhase != crown.phase && crown.phase == Finished)
    playSound(crown.arena.carrier == crown.local ? Sound::Win : Sound::GameOver, now);
  else if (oldCarrier != crown.arena.carrier && crown.phase == Playing) playSound(Sound::Pickup, now);

  uint32_t period = crown.host ? (crown.phase == Lobby ? 120 : 40) : 58 + crown.token % 13;
  if (crown.room && now - crownSentAt >= period && (crown.host || crown.phase != Closed || crown.leaving)) {
    uint8_t data[PACKET_SIZE];
    crown.write(data);
    BattleRadio::sendRaw(crown.host ? nullptr : crown.hostMac, data, sizeof(data));
    crownSentAt = now;
  }
  if (crown.leaving && now - crownLeftAt >= 260) closeCrown();
}
