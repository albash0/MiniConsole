#include "../MiniConsole.ino"
#include <cassert>
#include <cstdio>

void press(Key key, uint32_t now) {
  clockNow = now;
  for (auto &button : buttons) button = {};
  if (key != KEY_COUNT) buttons[key].pressed = true;
  handleInput(now);
}

BattleRadio::Message packet(uint8_t peer, uint32_t session, uint32_t sequence, int8_t rssi = -58) {
  BattleRadio::Message message{};
  message.mac[5] = peer;
  message.rssi = rssi;
  message.length = WirelessTest::PACKET_SIZE;
  WirelessTest::encode(session, sequence, message.data);
  return message;
}

void checkLoss() {
  WirelessTest::Receiver receiver;
  auto wrong = packet(1, 3, 16);
  wrong.length--;
  assert(!receiver.accept(wrong, 1));
  wrong.length++;
  wrong.data[0] ^= 0x80;
  assert(!receiver.accept(wrong, 1));
  assert(receiver.accept(packet(1, 3, 0xfffffffe), 10));
  assert(receiver.accept(packet(1, 3, 1), 20));
  assert(receiver.span == 4 && receiver.lossPercent() == 50);
  assert(receiver.accept(packet(1, 3, 0xffffffff), 40));
  assert(receiver.lossPercent() == 25);
  assert(!receiver.accept(packet(1, 3, 0xffffffff), 45));
  assert(!receiver.accept(packet(2, 3, 7), 50));
  assert(receiver.accept(packet(1, 3, 97), 60));
  assert(receiver.span == 32 && receiver.lossPercent() == 97);
  assert(!receiver.fresh(1560));
  assert(receiver.accept(packet(2, 3, 8, -80), 1560));
  assert(receiver.span == 1 && receiver.rssi == -80 && receiver.lossPercent() == 0);
  assert(receiver.accept(packet(2, 4, 1, -42), 1570));
  assert(receiver.session == 4 && receiver.rssi == -42 && receiver.lossPercent() == 0);
}

int main() {
  using namespace WirelessApp;
  checkLoss();
  Preferences::flash.clear();
  setup();
  assert(BattleRadio::gameProfile.packed() == 6);
  assert(BattleRadio::Profile::unpack(0x83).packed() == 6);

#ifdef MINICONSOLE_TFT114
  changeScreen(SETTINGS);
  settingItem = muteSettingItem();
  press(DOWN, 100);
  assert(settingItem == wirelessSettingItem());
#else
  changeScreen(SYSTEM_MENU);
  systemItem = SYSTEM_BUTTON_TEST;
  press(DOWN, 100);
  assert(systemItem == SYSTEM_WIRELESS);
#endif
  render(100);
  press(A, 110);
  assert(screen == WIRELESS_LINK && selected == CHANNEL_ROW);
  render(110);

  press(RIGHT, 120);
  assert(BattleRadio::gameProfile.channel == 11);
  press(RIGHT, 130);
  assert(BattleRadio::gameProfile.channel == 1);
  Preferences::failNextWrite = true;
  press(RIGHT, 140);
  assert(saveFailed && BattleRadio::gameProfile.channel == 1);
  press(DOWN, 150);
  press(RIGHT, 160);
  assert(!saveFailed && BattleRadio::gameProfile.longRange && prefs.getUChar(PROFILE_KEY, 0) == 0x81);
  BattleRadio::gameProfile = {};
  load();
  assert(BattleRadio::gameProfile.packed() == 0x81);
  press(DOWN, 170);
  press(A, 180);
  assert(testing && !radioError && BattleRadio::running && BattleRadio::activeProfile.packed() == 0x81);
  render(180);
  press(KEY_COUNT, 235);
  assert(sequence == 1);
  assert(receiver.accept(packet(1, 3, 10), 240));
  assert(receiver.accept(packet(1, 3, 13), 320));
  char signal[24], loss[8];
  summary(320, signal, loss);
  assert(!strcmp(signal, "-58 dBm") && !strcmp(loss, "50%"));
  render(320);
  summary(1900, signal, loss);
  assert(!strcmp(signal, "Signal lost") && !strcmp(loss, "--"));
  press(A, 1900);
  assert(!receiver.span);
  press(B, 1950);
  assert(!testing && !BattleRadio::running && screen == WIRELESS_LINK);
  press(B, 2000);
#ifdef MINICONSOLE_TFT114
  assert(screen == SETTINGS && settingItem == wirelessSettingItem());
#else
  assert(screen == SYSTEM_MENU && systemItem == SYSTEM_WIRELESS);
#endif

  assert(DecorativeApp::radio() && BattleRadio::activeProfile.packed() == 6);
  BattleRadio::stop();
  assert(BattleRadio::begin() && BattleRadio::activeProfile.packed() == 0x81);
  BattleRadio::stop();
  puts("Wireless UI: saved channel and LR, OLED/TFT controls, probe loss/wrap/recovery, game profile, and legacy lights passed.");
}
