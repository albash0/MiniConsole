#include "../MiniConsole.ino"
#include <cassert>

void press(Key key, uint32_t now) {
  clockNow = now;
  for (auto &button : buttons) button = {};
  if (key != KEY_COUNT) buttons[key].pressed = true;
  handleInput(now);
}

BattleRadio::Message packet(DecorativeLights::Command command, uint8_t brightness = 25,
                            uint8_t sender = 2, uint16_t wait = 0, uint8_t preset = 0) {
  using namespace DecorativeLights;
  BattleRadio::Message message{};
  message.mac[5] = sender;
  message.length = PacketSize;
  Packet p;
  p.command = command; p.session = 10; p.show = 1;
  p.wait = wait; p.brightness = brightness; p.preset = preset;
  if (command == Preload) p.pattern = Patterns[preset];
  encode(p, message.data);
  return message;
}

void testAnimation() {
  using namespace DecorativeLights;
  Twinkle a, b;
  a.start(0, 1);
  b.start(0, 2);
  bool red = false, green = false, white = false, differs = false;
  for (uint32_t now = 0; now < 20000; now += FadeFrameMs) {
    a.advance(now, 25);
    b.advance(now, 25);
    if (a.stage == Twinkle::Holding) {
      assert(a.holdMs >= 600 && a.holdMs <= 1200);
      red |= a.color == Color{64,0,0};
      green |= a.color == Color{0,64,0};
      white |= a.color == Color{64,64,64};
    }
    differs |= !(a.color == b.color);
  }
  assert(red && green && white && differs);

  a.start(500, 2);
  while (a.stage == Twinkle::Waiting) a.advance(a.next, 100);
  const uint32_t riseStart = a.fadeStarted;
  assert(a.color == Color{} && a.next == riseStart + 20);
  a.advance(riseStart + FadeInMs / 2, 100);
  const auto middle = a.color;
  assert(!(middle == Color{}) && !(middle == a.peak));
  a.advance(riseStart + FadeInMs, 100);
  assert(a.stage == Twinkle::Holding && a.color == a.peak);
  const uint32_t fallStart = a.next;
  a.advance(fallStart, 100);
  assert(a.stage == Twinkle::Dimming && a.next == fallStart + 20);
  a.advance(fallStart + a.fadeOutMs / 2, 100);
  assert(!(a.color == Color{}) && !(a.color == a.peak));
  a.advance(fallStart + a.fadeOutMs, 100);
  assert(a.stage == Twinkle::Waiting && a.color == Color{});

  a.start(0, 1);
  a.advance(0, 0);
  assert(a.next == 100 && a.color == Color{});
  a.advance(99, 0);
  assert(a.next == 100);
  a.advance(100, 0);
  assert(a.next == 200);
}

void testPackets() {
  using namespace DecorativeLights;
  Packet parsed;
  const auto good = packet(Preload);
  assert(decode(good.data, good.length, parsed) && !parsed.pattern.count && parsed.brightness == 25);
  auto bad = good;
  bad.data[16] = 101;
  assert(!decode(bad.data, bad.length, parsed));
  bad = good;
  bad.data[2] = 1;
  assert(!decode(bad.data, bad.length, parsed));
  const auto glow = packet(Preload, 50, 2, 0, 1);
  assert(decode(glow.data, glow.length, parsed) && parsed.pattern.count == 8);
  assert((scale(parsed.pattern.steps[0].color, parsed.brightness) == Color{0,14,41}));
}

void testFollower() {
  using namespace DecorativeApp;
  ConsoleLight::open();
  press(UP, 100);
  assert(ConsoleLight::selected == ConsoleLight::DECORATIVE_ROW);
  press(A, 130);
  assert(screen == DECORATIVE_SCREEN && phase == Choose);
  press(RIGHT, 160);
  press(A, 190);
  assert(phase == Join && !host && !rgbRed && !rgbGreen && !rgbBlue);
  receive(packet(Start), 250);
  assert(phase == Join);
  receive(packet(Preload), 300);
  assert(phase == Join && panelDark && brightness == 25 && !rgbRed && !rgbGreen && !rgbBlue);
  receive(packet(Start, 25, 3, 500), 350);
  receive(packet(Start, 50, 2, 500), 360);
  assert(phase == Join);
  receive(packet(Start, 25, 2, 500), 400);
  assert(phase == SleepPlay && !BattleRadio::running && !rgbRed && !rgbGreen && !rgbBlue);
  press(KEY_COUNT, 899);
  assert(!rgbRed && !rgbGreen && !rgbBlue);
  bool lit = false;
  for (uint32_t now = 900; now <= 1800; now += TwinkleTickMs) {
    press(KEY_COUNT, now);
    lit |= rgbRed || rgbGreen || rgbBlue;
    assert(rgbRed <= 64 && rgbGreen <= 64 && rgbBlue <= 64);
  }
  assert(lit);
  const uint32_t end = 900 + TwinkleLoopMs;
  press(KEY_COUNT, end);
  assert(phase == LoopListen && BattleRadio::running);
  const uint32_t randomState = twinkle.randomState;
  receive(packet(Running), end + 20);
  press(KEY_COUNT, end + 20);
  assert(phase == SleepPlay && !BattleRadio::running && randomState == twinkle.randomState);
  press(KEY_COUNT, end + TwinkleLoopMs);
  receive(packet(Stop), end + TwinkleLoopMs + 10);
  assert(phase == Join && !rgbRed && !rgbGreen && !rgbBlue);
  receive(packet(Start), end + TwinkleLoopMs + 20);
  assert(phase == Join);
  press(B, end + TwinkleLoopMs + 30);
  assert(screen == LIGHT_APP && !panelDark && !BattleRadio::running);
}

void testHost() {
  using namespace DecorativeApp;
  open();
  const uint32_t t = 30000;
  press(A, t);
  assert(phase == Host && host && preset == Christmas && brightness == DefaultBrightness);
  press(DOWN, t + 50);
  assert(brightnessRow);
  const auto oldShow = show;
  press(RIGHT, t + 100);
  assert(brightness == DefaultBrightness + 10 && show != oldShow && !preset);
  press(A, t + 200);
  assert(phase == Sending && prefs.getUChar(BrightnessKey, 0) == brightness);
  press(KEY_COUNT, launchAt);
  assert(phase == Active && !panelDark && !idle(clockNow));
  press(LEFT, launchAt + 2000);
  assert(phase == Active && !panelDark && !idle(clockNow) && brightness == DefaultBrightness + 10);
  press(B, clockNow + 10);
  assert(phase == Stopping && !panelDark);
  press(KEY_COUNT, launchAt);
  assert(phase == Host);
  press(B, clockNow + 10);
  open();
  assert(brightness == DefaultBrightness + 10);
  prefs.putUChar(BrightnessKey, 15);
  open();
  assert(brightness == 20);
  press(A, 50000);
  press(DOWN, 50050);
  for (uint32_t n = 0; n < 3; ++n) press(LEFT, 50100 + n * 50);
  assert(brightness == 0);
  for (uint32_t n = 0; n < 11; ++n) press(RIGHT, 50300 + n * 50);
  assert(brightness == 100);
}

int main() {
  setup();
  testAnimation();
  testPackets();
  testFollower();
  testHost();
  puts("Decorative lights: independent fades, percent preload, awake host, dark standby, local loop and remote stop passed.");
}
