#pragma once
#include <Adafruit_SSD1306.h>
#include <Wire.h>
#include <string.h>

class ConsoleOLED : public Adafruit_SSD1306 {
public:
  explicit ConsoleOLED(TwoWire &wire)
    : Adafruit_SSD1306(Columns, Pages * 8, &wire, -1, 400000, 400000), wire_(wire) {}

  bool begin(uint8_t address) {
    address_ = 0;
    valid_ = false;
    // Keep the custom I2C pin assignments from setup().
    if (!Adafruit_SSD1306::begin(SSD1306_SWITCHCAPVCC, address, false, false)) return false;
    address_ = address;
    return true;
  }

  void display() {
    if (!address_) return;
    const uint8_t *frame = getBuffer();
    int firstColumn = 0, lastColumn = Columns - 1, firstPage = 0, lastPage = Pages - 1;
    if (valid_) {
      firstColumn = Columns;
      firstPage = Pages;
      lastColumn = lastPage = -1;
      // Compare completed frames in the panel's physical page order. This
      // catches erased pixels and changes under every logical rotation.
      for (int page = 0; page < Pages; ++page) {
        for (int column = 0; column < Columns; ++column) {
          const int offset = page * Columns + column;
          if (frame[offset] == sent_[offset]) continue;
          if (column < firstColumn) firstColumn = column;
          if (column > lastColumn) lastColumn = column;
          if (page < firstPage) firstPage = page;
          lastPage = page;
        }
      }
      if (lastPage < 0) return;
    }

    const uint8_t window[] = {
      0x20, 0x00, // Horizontal addressing. Advance to the next page at the end of each row.
      0x21, uint8_t(firstColumn), uint8_t(lastColumn),
      0x22, uint8_t(firstPage), uint8_t(lastPage),
    };
    valid_ = false;
    if (!send(0x00, window, sizeof(window))) return;
    const int width = lastColumn - firstColumn + 1;
    const uint8_t *data = frame + firstPage * Columns + firstColumn;
    if (width == Columns) {
      if (!sendPixels(data, (lastPage - firstPage + 1) * Columns)) return;
    } else {
      for (int page = firstPage; page <= lastPage; ++page) {
        if (!sendPixels(frame + page * Columns + firstColumn, width)) return;
      }
    }
    // Any I2C error invalidates the mirror and triggers a full retry.
    memcpy(sent_, frame, sizeof(sent_));
    valid_ = true;
  }

private:
  static constexpr int Columns = 128, Pages = 8, PayloadLimit = I2C_BUFFER_LENGTH - 1;
  TwoWire &wire_;
  uint8_t address_ = 0;
  bool valid_ = false;
  uint8_t sent_[Columns * Pages];

  bool sendPixels(const uint8_t *data, int count) {
    for (int offset = 0; offset < count; offset += PayloadLimit) {
      const int remaining = count - offset;
      if (!send(0x40, data + offset, remaining < PayloadLimit ? remaining : PayloadLimit))
        return false;
    }
    return true;
  }

  bool send(uint8_t control, const uint8_t *data, size_t count) {
    wire_.beginTransmission(address_);
    const bool buffered = wire_.write(control) == 1 && wire_.write(data, count) == count;
    return wire_.endTransmission() == 0 && buffered;
  }
};
