#include <cassert>
#include <cstdio>
#include <cstring>
#include "../ConsoleOLED.h"

namespace {
uint8_t panel[128 * 8];
uint8_t firstColumn, lastColumn, firstPage, lastPage, column, page;
int commands, payloadBytes, failAfter = -1;

int receive(int address, const uint8_t *packet, size_t count) {
  assert(address == 0x3D && count > 1 && count <= I2C_BUFFER_LENGTH);
  if (packet[0] == 0x00) {
    assert(count == 9 && packet[1] == 0x20 && packet[2] == 0);
    assert(packet[3] == 0x21 && packet[6] == 0x22);
    firstColumn = column = packet[4];
    lastColumn = packet[5];
    firstPage = page = packet[7];
    lastPage = packet[8];
    assert(firstColumn <= lastColumn && lastColumn < 128);
    assert(firstPage <= lastPage && lastPage < 8);
    ++commands;
    return 0;
  }

  assert(packet[0] == 0x40);
  for (size_t i = 1; i < count; ++i) {
    if (payloadBytes == failAfter) return 3;
    panel[page * 128 + column] = packet[i];
    ++payloadBytes;
    if (column == lastColumn) {
      column = firstColumn;
      page = page == lastPage ? firstPage : page + 1;
    } else {
      ++column;
    }
  }
  return 0;
}
}

int main() {
  static_assert(sizeof(panel) == 1024);
  Wire.receive = receive;
  ConsoleOLED oled(Wire);
  assert(oled.begin(0x3D));
  auto *frame = oled.getBuffer();
  memset(frame, 0, sizeof(panel));

  oled.display();
  assert(commands == 1 && payloadBytes == 1024);
  oled.display();
  assert(commands == 1 && payloadBytes == 1024);

  frame[2 * 128 + 5] = 0x23;
  frame[3 * 128 + 10] = 0x71;
  oled.display();
  assert(firstPage == 2 && lastPage == 3 && firstColumn == 5 && lastColumn == 10);
  assert(commands == 2 && payloadBytes == 1036 && !memcmp(panel, frame, sizeof(panel)));

  frame[2 * 128 + 5] = 0;
  oled.display();
  assert(commands == 3 && payloadBytes == 1037 && !memcmp(panel, frame, sizeof(panel)));

  frame[0] = frame[127] = 0x55;
  failAfter = payloadBytes + I2C_BUFFER_LENGTH - 1;
  oled.display();
  assert(commands == 4 && payloadBytes == failAfter);
  payloadBytes = 0;
  failAfter = -1;
  oled.display();
  assert(commands == 5 && payloadBytes == 1024 && !memcmp(panel, frame, sizeof(panel)));
  oled.display();
  assert(commands == 5);

  assert(oled.begin(0x3D));
  payloadBytes = 0;
  oled.display();
  assert(commands == 6 && payloadBytes == 1024);
  puts("OLED transfers passed: address, physical page window, unchanged frames, erasure, error retry and reinitialization.");
}
