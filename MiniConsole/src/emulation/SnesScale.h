#pragma once

#include <stdint.h>

namespace SnesApp {

// Each source frame has a fixed pitch, including frames drawn in high resolution
// modes. Cache the column map across every line and every frame of that mode.
template<int Width, int Height>
class FrameScale {
public:
  void copy(uint16_t *output, const uint16_t *source, int pitch, int width, int height, bool flipped) {
    if (width != sourceWidth || flipped != reverse) {
      sourceWidth = width;
      reverse = flipped;
      for (int x = 0; x < Width; ++x)
        columns[x] = (flipped ? Width - 1 - x : x) * width / Width;
    }
    for (int y = 0; y < Height; ++y) {
      const int sy = (flipped ? Height - 1 - y : y) * height / Height;
      const uint16_t *src = source + sy * pitch;
      uint16_t *dst = output + y * Width;
      for (int x = 0; x < Width; ++x) dst[x] = src[columns[x]];
    }
  }

private:
  int sourceWidth = 0;
  bool reverse = false;
  uint16_t columns[Width]{};
};

} // namespace SnesApp
