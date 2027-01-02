#pragma once
#include <stdint.h>

namespace Pong {
constexpr int Scale = 16, Width = 224, Height = 94, Face = 12;
constexpr int HalfPaddle = 11, Radius = 2, Center = Height / 2, MaxScore = 7;
constexpr uint8_t SnapshotSize = 10;

enum Event : uint8_t { None, Bounce, Point };

struct Game {
  int16_t x = Width * Scale / 2, y = Center * Scale;
  int16_t vx = 0, vy = 0;
  int8_t paddle[2] = {Center, Center};
  uint8_t score[2]{}, serve = 38;
  bool rightward = true;

  bool finished() const { return score[0] == MaxScore || score[1] == MaxScore; }

  Event step(int8_t left, int8_t right) {
    if (finished()) return None;
    const int8_t movement[] = {left, right};
    for (int i = 0; i < 2; ++i) {
      const int position = paddle[i] + movement[i] * 3;
      paddle[i] = position < HalfPaddle ? HalfPaddle : position > Height - HalfPaddle ? Height - HalfPaddle : position;
    }
    if (serve) {
      if (--serve == 0) {
        vx = rightward ? 45 : -45;
        vy = ((score[0] + score[1]) & 1) ? -17 : 17;
      }
      return None;
    }

    x += vx;
    y += vy;
    if (y < Radius * Scale) {
      y = 2 * Radius * Scale - y;
      vy = -vy;
    } else if (y > (Height - Radius) * Scale) {
      y = 2 * (Height - Radius) * Scale - y;
      vy = -vy;
    }

    const int side = vx > 0;
    const int boundary = (side ? Width - Face : Face) * Scale;
    const bool crossing = side ? x >= boundary && x - vx < boundary : x <= boundary && x - vx > boundary;
    if (crossing) {
      const int offset = y / Scale - paddle[side];
      if (offset >= -HalfPaddle - Radius && offset <= HalfPaddle + Radius) {
        const int speed = side ? vx : -vx;
        vx = (side ? -1 : 1) * (speed < 85 ? speed + 5 : 90);
        x = 2 * boundary - x;
        vy = offset ? offset * 4 : (vy < 0 ? -9 : 9);
        return Bounce;
      }
    }
    if (x > 0 && x < Width * Scale) return None;
    ++score[x < Width * Scale ? 1 : 0];
    rightward = x >= Width * Scale;
    x = Width * Scale / 2;
    y = Center * Scale;
    vx = vy = 0;
    serve = 38;
    return Point;
  }

  void encode(uint8_t *out) const {
    out[0] = x; out[1] = x >> 8;
    out[2] = y; out[3] = y >> 8;
    out[4] = paddle[0]; out[5] = paddle[1];
    out[6] = score[0]; out[7] = score[1];
    out[8] = serve;
    out[9] = rightward;
  }

  bool decode(const uint8_t *in) {
    const int nextX = in[0] | (in[1] << 8), nextY = in[2] | (in[3] << 8);
    if (nextX > Width * Scale || nextY > Height * Scale ||
        in[4] < HalfPaddle || in[4] > Height - HalfPaddle ||
        in[5] < HalfPaddle || in[5] > Height - HalfPaddle ||
        in[6] > MaxScore || in[7] > MaxScore || (in[6] == MaxScore && in[7] == MaxScore) ||
        in[8] > 38 || in[9] > 1) return false;
    x = nextX; y = nextY;
    paddle[0] = in[4]; paddle[1] = in[5];
    score[0] = in[6]; score[1] = in[7];
    serve = in[8]; rightward = in[9] != 0;
    return true;
  }
};
}
