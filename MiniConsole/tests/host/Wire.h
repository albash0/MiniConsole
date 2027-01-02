#pragma once
#include <cstddef>
#include <cstdint>

#define I2C_BUFFER_LENGTH 128

struct TwoWire {
  using Receiver = int (*)(int, const uint8_t *, size_t);
  Receiver receive = nullptr;

  void begin(int, int) {}
  void setClock(int) {}
  void setTimeOut(int) {}
  void beginTransmission(int address) {
    address_ = address;
    length_ = 0;
  }
  size_t write(uint8_t byte) {
    if (length_ == sizeof(packet_)) return 0;
    packet_[length_++] = byte;
    return 1;
  }
  size_t write(const uint8_t *bytes, size_t count) {
    size_t written = 0;
    while (written < count && write(bytes[written])) ++written;
    return written;
  }
  int endTransmission() { return receive ? receive(address_, packet_, length_) : 0; }

private:
  int address_ = 0;
  size_t length_ = 0;
  uint8_t packet_[I2C_BUFFER_LENGTH];
};

static TwoWire Wire;
