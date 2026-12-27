#pragma once
#include <stdint.h>
#include <string.h>

// Pocket Partners — Pico Park style co-op expansion.
// 2–4 players, expanded single-screen levels, grab/rope, moving platforms,
// fans, ice, one-way platforms, breakable blocks, colored keys/doors.
// Fixed-step host-authoritative physics at 33 ms per tick.
namespace PocketPartners {
constexpr int MAX_PLAYERS = 4;
constexpr int MAX_CRATES = 4;
constexpr int MAX_MOVERS = 4;
constexpr int MAX_FANS = 4;
constexpr int W = 30, H = 12, TILE = 12, FP = 16;
constexpr int PW = 8, PH = 10;
constexpr int LEVELS = 32;
constexpr int WORLDS = 4;

// Rope/grab constants
constexpr int GRAB_RANGE = 2 * TILE * FP;      // max distance to initiate grab
constexpr int ROPE_MAX = 3 * TILE * FP;        // max rope length while grabbing
constexpr int ROPE_SLACK = TILE * FP;          // slack before pulling starts
constexpr int GRAB_PULL = 20;                  // pull strength per tick
constexpr int THROW_IMPULSE = 40;              // impulse when releasing grab

enum Tile : uint8_t {
  AIR = 0,
  WALL = 1,
  SPIKE = 2,
  KEY = 3,
  EXIT = 4,
  PLATE = 5,
  GATE = 6,
  MOVING = 7,       // moving platform (carries players)
  FAN = 8,          // wind fan (blows players)
  ICE = 9,          // slippery ice (low friction)
  ONE_WAY = 10,     // one-way platform (solid from top, passable from below)
  BREAKABLE = 11,   // breakable block (crate falling on it breaks it)
  CKEY1 = 12, CKEY2 = 13, CKEY3 = 14, CKEY4 = 15,  // colored keys
  CDOOR1 = 16, CDOOR2 = 17, CDOOR3 = 18, CDOOR4 = 19,  // colored doors
};

enum Stage : uint8_t { PLAY, FAILED, CLEARED, COMPLETE, CLOSED };

enum Control : uint8_t { MOVE_LEFT = 1, MOVE_RIGHT = 2, PUSH = 4, GRAB = 8 };

struct Body {
  int16_t x = 0, y = 0, vx = 0, vy = 0;
  bool grounded = false;
  int8_t support = -1;      // player index carrying this one (stacking)
  int8_t grabbedBy = -1;    // player index grabbing this one
  int8_t grabTarget = -1;   // player index this one is grabbing (-1 = none)
  int16_t grabDist = 0;     // current rope distance
  uint8_t faceDir = 1;      // 1 = right, 0 = left
  bool onIce = false;
};

struct Input {
  uint8_t held = 0, jump = 0, pause = 0, retry = 0, quit = 0;
};

struct MovingPlat {
  int16_t x = 0, y = 0;     // position (FP units)
  int8_t w = 1;             // width in tiles
  int8_t dx = 1, dy = 0;    // direction
  int16_t range = 0;        // travel range in FP
  int16_t traveled = 0;     // distance traveled (0..range, then reverse)
  int16_t startX = 0, startY = 0;
  bool returning = false;
};

struct Fan {
  int16_t x = 0, y = 0, w = 0, h = 0;  // area (FP units)
  int8_t dirX = 1, dirY = 0;           // wind direction
  int16_t strength = 16;               // force per tick
};

struct Game {
  Body players[MAX_PLAYERS];
  Body crates[MAX_CRATES];
  uint8_t tiles[H][W]{};
  uint8_t playerCount = 2;
  uint8_t crateCount = 0;
  uint8_t level = 0;
  Stage stage = PLAY;
  bool key = false;
  bool gate = false;
  uint8_t ckeys[4] = {};          // colored keys collected (bitmask per color)
  uint8_t coyote[MAX_PLAYERS]{};
  uint8_t jumpBuffer[MAX_PLAYERS]{};
  uint16_t deaths = 0, gateGrace = 0;
  uint32_t ticks = 0;
  MovingPlat movers[MAX_MOVERS];
  uint8_t moverCount = 0;
  Fan fans[MAX_FANS];
  uint8_t fanCount = 0;

  static const char *name(int i);
  static const char *hint(int i);
  static const char *worldName(int w);

  void tile(int x, int y, Tile t) {
    if (x >= 0 && x < W && y >= 0 && y < H) tiles[y][x] = t;
  }
  void platform(int x, int y, int n) { for (int i = 0; i < n; ++i) tile(x + i, y, WALL); }
  void barrier(int x) { tile(x, H - 2, GATE); tile(x, H - 1, GATE); }

  void crate(int x, int y) {
    Body &b = crates[crateCount++];
    b = Body{};
    b.x = x * TILE * FP;
    b.y = y * TILE * FP;
  }

  void load(uint8_t n, bool keepDeaths = false);

  // Collision / physics
  static bool overlap(int x, int y, int w, int h, int a, int b, int aw, int ah) {
    return x < a + aw && x + w > a && y < b + ah && y + h > b;
  }
  bool solid(int x, int y) const {
    if (x < 0 || x >= W || y < 0) return true;
    if (y >= H) return false;
    uint8_t t = tiles[y][x];
    return t == WALL || t == ONE_WAY ||
           (t == GATE && !gate) ||
           (t >= CDOOR1 && t <= CDOOR4 && !cDoorOpen(t));
  }
  bool cDoorOpen(uint8_t t) const {
    int idx = int(t) - int(CDOOR1);
    return idx >= 0 && idx < 4 && (ckeys[idx] & 1);
  }
  bool terrain(int x, int y, int w, int h, bool ignoreOneWay = false) const {
    for (int r = y / (TILE * FP); r <= (y + h - 1) / (TILE * FP); ++r)
      for (int c = x / (TILE * FP); c <= (x + w - 1) / (TILE * FP); ++c)
        if (solid(c, r)) return true;
    for (int k = 0; k < moverCount; ++k) {
      const auto &platform = movers[k];
      if (overlap(x, y, w, h, platform.x, platform.y, platform.w * TILE * FP, TILE * FP))
        return true;
    }
    if (!ignoreOneWay) {
      int bottom = (y + h - 1) / (TILE * FP);
      for (int c = x / (TILE * FP); c <= (x + w - 1) / (TILE * FP); ++c)
        if (oneWay(c, bottom) && y + h <= bottom * TILE * FP + FP) return true;
    }
    return x < TILE * FP || x + w > (W - 1) * TILE * FP || y < 0;
  }
  bool oneWay(int x, int y) const {
    if (x < 0 || x >= W || y < 0 || y >= H) return false;
    return tiles[y][x] == ONE_WAY;
  }
  bool crateFits(int id, int x, int y) const {
    if (terrain(x, y, TILE * FP, TILE * FP)) return false;
    for (int i = 0; i < crateCount; ++i)
      if (i != id && overlap(x, y, TILE * FP, TILE * FP, crates[i].x, crates[i].y, TILE * FP, TILE * FP)) return false;
    for (int i = 0; i < playerCount; ++i)
      if (overlap(x, y, TILE * FP, TILE * FP, players[i].x, players[i].y, PW * FP, PH * FP)) return false;
    return true;
  }
  bool blocked(int id, int x, int y, bool push, int dx) {
    if (terrain(x, y, PW * FP, PH * FP)) return true;
    for (int i = 0; i < crateCount; ++i)
      if (overlap(x, y, PW * FP, PH * FP, crates[i].x, crates[i].y, TILE * FP, TILE * FP)) {
        if (!push || !dx || !crateFits(i, crates[i].x + dx, crates[i].y)) return true;
        crates[i].x += dx;
      }
    for (int i = 0; i < playerCount; ++i)
      if (i != id && overlap(x, y, PW * FP, PH * FP, players[i].x, players[i].y, PW * FP, PH * FP)) return true;
    return false;
  }
  static int clamp(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }

  void horizontal(int id, int dx, bool push) {
    Body &p = players[id];
    int start = p.x;
    while (dx) {
      int step = clamp(dx, -FP, FP);
      if (blocked(id, p.x + step, p.y, push, step)) break;
      p.x += step;
      dx -= step;
    }
    int moved = p.x - start;
    p.faceDir = moved > 0 ? 1 : (moved < 0 ? 0 : p.faceDir);

    // Carry riders (stacking)
    for (int r = 0; r < playerCount; ++r) {
      if (r == id) continue;
      if (players[r].support == id) {
        int d = p.x - start;
        if (!terrain(players[r].x + d, players[r].y, PW * FP, PH * FP)) {
          bool ok = true;
          for (int i = 0; i < crateCount; ++i)
            if (overlap(players[r].x + d, players[r].y, PW * FP, PH * FP, crates[i].x, crates[i].y, TILE * FP, TILE * FP)) { ok = false; break; }
          for (int i = 0; i < playerCount; ++i)
            if (i != r && i != id &&
                overlap(players[r].x + d, players[r].y, PW * FP, PH * FP, players[i].x, players[i].y, PW * FP, PH * FP)) { ok = false; break; }
          if (ok) players[r].x += d;
        }
      }
    }

    // Grab rope: if grabbing someone, pull them along
    applyGrab(id);
  }

  void vertical(int id) {
    Body &p = players[id];
    p.grounded = false;
    p.support = -1;
    p.onIce = false;
    int dy = p.vy;
    while (dy) {
      int step = clamp(dy, -FP, FP);
      if (blocked(id, p.x, p.y + step, false, 0)) {
        if (step > 0) {
          p.grounded = true;
          p.vy = 0;
          for (int r = 0; r < playerCount; ++r) {
            if (r == id) continue;
            const auto &q = players[r];
            if (p.y + PH * FP <= q.y && p.y + PH * FP + FP >= q.y &&
                p.x + PW * FP > q.x && p.x < q.x + PW * FP) {
              p.support = r;
            }
          }
          int tx = (p.x + PW * FP / 2) / (TILE * FP);
          int ty = (p.y + PH * FP) / (TILE * FP);
          if (tx >= 0 && tx < W && ty >= 0 && ty < H && tiles[ty][tx] == ICE) p.onIce = true;
        }
        break;
      }
      p.y += step;
      dy -= step;
    }
    int tx = (p.x + PW * FP / 2) / (TILE * FP);
    int ty = (p.y + PH * FP) / (TILE * FP);
    if (tx >= 0 && tx < W && ty >= 0 && ty < H && tiles[ty][tx] == ICE) p.onIce = true;
  }

  bool touches(const Body &p, int x, int y) const {
    return overlap(p.x, p.y, PW * FP, PH * FP, x * TILE * FP, y * TILE * FP, TILE * FP, TILE * FP);
  }
  bool pressure(int x, int y) const {
    int a = x * TILE * FP, b = (y + 1) * TILE * FP;
    for (int i = 0; i < playerCount; ++i)
      if (players[i].x + PW * FP > a && players[i].x < a + TILE * FP &&
          players[i].y + PH * FP >= b - FP && players[i].y + PH * FP <= b + FP) return true;
    for (int i = 0; i < crateCount; ++i) {
      const auto &c = crates[i];
      if (c.x + TILE * FP > a && c.x < a + TILE * FP &&
          c.y + TILE * FP >= b - FP && c.y + TILE * FP <= b + FP) return true;
    }
    return false;
  }

  // Grab / rope mechanics
  void applyGrab(int id) {
    Body &p = players[id];
    if (p.grabTarget < 0) return;
    Body &t = players[p.grabTarget];
    int16_t dx = t.x - p.x;
    int16_t dy = t.y - p.y;
    int32_t dist2 = int32_t(dx) * dx + int32_t(dy) * dy;
    int16_t maxDist = ROPE_MAX;
    p.grabDist = int16_t(sqrt32(dist2));
    if (dist2 > int32_t(maxDist) * maxDist) {
      int16_t dist = int16_t(sqrt32(dist2));
      if (dist > 0) {
        int16_t pull = (dist - ROPE_SLACK) > GRAB_PULL ? GRAB_PULL : (dist - ROPE_SLACK);
        if (pull > 0) {
          t.x += (dx * pull) / dist;
          t.y += (dy * pull) / dist;
        }
      }
    }
    // Swing: if grabber is falling, give grabbed player a downward impulse
    if (p.vy > 40 && !p.grounded) {
      t.vy += 10;
    }
  }

  int tryGrab(int id) {
    Body &p = players[id];
    if (p.grabTarget >= 0) return -1;
    for (int i = 0; i < playerCount; ++i) {
      if (i == id) continue;
      Body &t = players[i];
      if (t.grabbedBy >= 0) continue;
      int16_t dx = t.x - p.x, dy = t.y - p.y;
      int32_t dist2 = int32_t(dx) * dx + int32_t(dy) * dy;
      if (dist2 <= int32_t(GRAB_RANGE) * GRAB_RANGE) return i;
    }
    return -1;
  }

  void releaseGrab(int id) {
    Body &p = players[id];
    if (p.grabTarget < 0) return;
    Body &t = players[p.grabTarget];
    t.grabbedBy = -1;
    int throwDir = p.faceDir ? 1 : -1;
    t.vx = throwDir * THROW_IMPULSE;
    t.vy = -20;
    p.grabTarget = -1;
  }

  void updateGrabRelease(int id, bool heldGrab) {
    Body &p = players[id];
    if (heldGrab) {
      if (p.grabTarget < 0) {
        int tgt = tryGrab(id);
        if (tgt >= 0) {
          p.grabTarget = tgt;
          players[tgt].grabbedBy = id;
        }
      }
    } else {
      if (p.grabTarget >= 0) releaseGrab(id);
    }
    if (p.grabbedBy >= 0 && players[p.grabbedBy].grabTarget != id) {
      p.grabbedBy = -1;
    }
  }

  void updateMovers() {
    for (int m = 0; m < moverCount; ++m) {
      auto &mp = movers[m];
      const int oldX = mp.x, oldY = mp.y;
      mp.traveled = clamp(mp.traveled + (mp.returning ? -2 : 2), 0, mp.range);
      mp.returning = mp.traveled == mp.range || (mp.returning && mp.traveled != 0);
      mp.x = mp.startX + mp.dx * mp.traveled;
      mp.y = mp.startY + mp.dy * mp.traveled;
      const int dx = mp.x - oldX, dy = mp.y - oldY;
      const int right = oldX + mp.w * TILE * FP;
      for (int i = 0; i < playerCount; ++i) {
        auto &player = players[i];
        const int feet = player.y + PH * FP;
        if (player.grounded && feet <= oldY && feet >= oldY - FP &&
            player.x + PW * FP > oldX && player.x < right &&
            !blocked(i, player.x + dx, player.y + dy, false, 0)) {
          player.x += dx;
          player.y += dy;
        }
      }
      for (int i = 0; i < crateCount; ++i) {
        auto &crate = crates[i];
        const int feet = crate.y + TILE * FP;
        if (feet <= oldY && feet >= oldY - FP && crate.x + TILE * FP > oldX &&
            crate.x < right && crateFits(i, crate.x + dx, crate.y + dy)) {
          crate.x += dx;
          crate.y += dy;
        }
      }
    }
  }

  void updateFans() {
    for (int f = 0; f < fanCount; ++f) {
      auto &fn = fans[f];
      for (int i = 0; i < playerCount; ++i) {
        auto &pl = players[i];
        if (pl.x + PW * FP > fn.x && pl.x < fn.x + fn.w * TILE * FP &&
            pl.y + PH * FP > fn.y && pl.y < fn.y + fn.h * TILE * FP) {
          pl.vx += fn.dirX * fn.strength / 4;
          pl.vy += fn.dirY * fn.strength / 4;
          if (fn.dirX != 0) pl.faceDir = fn.dirX > 0 ? 1 : 0;
        }
      }
      for (int j = 0; j < crateCount; ++j) {
        auto &cr = crates[j];
        if (cr.x + TILE * FP > fn.x && cr.x < fn.x + fn.w * TILE * FP &&
            cr.y + TILE * FP > fn.y && cr.y < fn.y + fn.h * TILE * FP) {
          cr.x += fn.dirX * fn.strength / 8;
        }
      }
    }
  }

  void switches() {
    int total = 0, down = 0;
    for (int y = 0; y < H; ++y)
      for (int x = 0; x < W; ++x)
        if (tiles[y][x] == PLATE) { ++total; down += pressure(x, y); }
    bool active = total && down > 0;
    if (active) gateGrace = 60; else if (gateGrace) --gateGrace;

    bool occupied = false;
    for (int y = 0; y < H; ++y)
      for (int x = 0; x < W; ++x)
        if (tiles[y][x] == GATE) {
          for (int i = 0; i < playerCount; ++i) occupied |= touches(players[i], x, y);
          for (int i = 0; i < crateCount; ++i)
            occupied |= overlap(crates[i].x, crates[i].y, TILE * FP, TILE * FP, x * TILE * FP, y * TILE * FP, TILE * FP, TILE * FP);
        }
    gate = gateGrace || occupied;
  }

  int sqrt32(int32_t v) const {
    if (v <= 0) return 0;
    uint32_t x = uint32_t(v);
    uint32_t res = 0;
    uint32_t bit = 1u << 30;
    while (bit > x) bit >>= 2;
    while (bit) {
      if (x >= res + bit) {
        x -= res + bit;
        res = (res >> 1) + bit;
      } else {
        res >>= 1;
      }
      bit >>= 2;
    }
    return int16_t(res);
  }

  void step(const Input in[MAX_PLAYERS], const bool jump[MAX_PLAYERS]) {
    if (stage != PLAY) return;
    ++ticks;
    updateMovers();
    updateFans();
    switches();

    for (int i = 0; i < playerCount; ++i) {
      auto &p = players[i];
      if (p.grounded) coyote[i] = 4;
      else if (coyote[i]) --coyote[i];
      if (jump[i]) jumpBuffer[i] = 4;
      else if (jumpBuffer[i]) --jumpBuffer[i];
      if (jumpBuffer[i] && coyote[i]) {
        p.vy = -69;
        p.grounded = false;
        p.support = -1;
        coyote[i] = jumpBuffer[i] = 0;
      }
      if (p.onIce && p.grounded) p.vx = (p.vx * 3) / 4;
      else if (!p.onIce && p.grounded) p.vx = (p.vx * 2) / 3;
      int16_t vx = ((in[i].held & MOVE_RIGHT) ? 32 : 0) - ((in[i].held & MOVE_LEFT) ? 32 : 0);
      if (!p.onIce) vx = clamp(vx, -32, 32);
      p.vx = vx;
      horizontal(i, p.vx, in[i].held & PUSH);
      updateGrabRelease(i, in[i].held & GRAB);
    }

    // Vertical: bottom to top
    int order[MAX_PLAYERS];
    for (int i = 0; i < playerCount; ++i) order[i] = i;
    for (int i = 0; i < playerCount - 1; ++i)
      for (int j = i + 1; j < playerCount; ++j)
        if (players[order[i]].y < players[order[j]].y) { int tmp = order[i]; order[i] = order[j]; order[j] = tmp; }

    for (int n = 0; n < playerCount; ++n) {
      int i = order[n];
      players[i].vy = clamp(players[i].vy + 5, -80, 80);
      vertical(i);
    }

    for (int i = 0; i < crateCount; ++i) {
      auto &c = crates[i];
      c.vy = clamp(c.vy + 5, 0, 80);
      int dy = c.vy;
      while (dy) {
        int s = clamp(dy, 0, FP);
        int cx = c.x / (TILE * FP), cy = (c.y + TILE * FP) / (TILE * FP);
        bool hit = false;
        if (cx >= 0 && cx < W && cy < H) {
          uint8_t t = tiles[cy][cx];
          if (t == WALL || (t == GATE && !gate) ||
              (t >= CDOOR1 && t <= CDOOR4 && !cDoorOpen(t))) hit = true;
          if (t == BREAKABLE) { hit = true; tiles[cy][cx] = AIR; }
        }
        if (!crateFits(i, c.x, c.y + s) || hit) { c.vy = 0; break; }
        c.y += s;
        dy -= s;
      }
      if (c.y > (H * TILE + 4) * FP) stage = FAILED;
    }

    switches();
    bool atExit[MAX_PLAYERS] = {false, false, false, false};
    for (int i = 0; i < playerCount; ++i) {
      const auto &p = players[i];
      if (p.y > (H * TILE + 4) * FP) stage = FAILED;
      for (int y = 0; y < H; ++y) {
        for (int x = 0; x < W; ++x) {
          uint8_t t = tiles[y][x];
          if (t == KEY && !key && touches(p, x, y)) key = true;
          if (t >= CKEY1 && t <= CKEY4 && !(ckeys[t - CKEY1] & 1) && touches(p, x, y)) {
            ckeys[t - CKEY1] |= 1;
            tiles[y][x] = AIR;
          }
          if (t == SPIKE && touches(p, x, y)) stage = FAILED;

        }
      }
    }
    int exitX = 0, exitY = 0;
    bool foundExit = false;
    for (int y = 0; y < H && !foundExit; ++y)
      for (int x = 0; x < W; ++x)
        if (tiles[y][x] == EXIT) { exitX = x; exitY = y; foundExit = true; }
    if (foundExit) {
      for (int i = 0; i < playerCount; ++i) {
        const Body &player = players[i];
        const int playerCenter = player.x + PW * FP / 2;
        const int doorCenter = (exitX * TILE + TILE / 2) * FP;
        const int dx = playerCenter - doorCenter;
        const int doorY = exitY * TILE * FP;
        // Let a group stand together at the door instead of competing for the
        // same single tile. A closed gate or wall still separates the group.
        if (dx < -2 * TILE * FP || dx > 2 * TILE * FP ||
            player.y < doorY - PH * FP || player.y > doorY + 2 * TILE * FP) continue;
        const int left = dx < 0 ? playerCenter : doorCenter;
        const int span = dx < 0 ? -dx : dx;
        atExit[i] = !terrain(left, player.y + PH * FP / 2, span + 1, 1, true);
      }
    }
    if (stage == FAILED) { ++deaths; return; }

    bool allAtExit = true;
    for (int i = 0; i < playerCount; ++i) if (!atExit[i]) { allAtExit = false; break; }
    if (key && allAtExit) {
      stage = (level == LEVELS - 1) ? COMPLETE : CLEARED;
    }
  }
};

// ---------- Level data ----------

// Character key for level grids:
//  . = AIR     # = WALL     * = SPIKE     k = KEY     e = EXIT
//  p = PLATE   g = GATE     m = MOVING    f = FAN     i = ICE
//  o = ONE_WAY b = BREAKABLE
//  1-4 = CKEY1-4   A-D = CDOOR1-4   C = crate start marker

static const char *levelGrids[LEVELS][H] = {
  // ---------- World 1: The Basics ----------
  {
    "##############################",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#       k            e       #",
    "#                            #",
    "##############################",
  },
  {
    "##############################",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#        ###                 #",
    "#       k#    e              #",
    "#                            #",
    "##############################",
  },
  {
    "##############################",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#   p        ggg        e    #",
    "#   k                        #",
    "#                            #",
    "##############################",
  },
  {
    "##############################",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#   k                        #",
    "#        p  ggg e            #",
    "##############################",
  },
  {
    "##############################",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#    ###****###                #",
    "#    k#   #    e             #",
    "#                            #",
    "##############################",
  },
  {
    "##############################",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#   p        p     gg e      #",
    "#   k                        #",
    "#                            #",
    "##############################",
  },
  {
    "##############################",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#         ###                #",
    "#        # #                 #",
    "#        # #                 #",
    "#                            #",
    "#       k           e        #",
    "#                            #",
    "##############################",
  },
  {
    "##############################",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#            ###             #",
    "#            #               #",
    "#            #               #",
    "#   p        #   gg    e     #",
    "#   k                        #",
    "#                            #",
    "##############################",
  },

  // ---------- World 2: The Factory ----------
  {
    "##############################",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#     m  m  m  m   m         #",
    "#     k              e       #",
    "#                            #",
    "##############################",
  },
  {
    "##############################",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#   fff k   e fff            #",
    "#                            #",
    "##############################",
  },
  {
    "##############################",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#     m  m  m    ###         #",
    "#     k  #    #   e   #      #",
    "#                            #",
    "##############################",
  },
  {
    "##############################",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#   f    k       e   f       #",
    "#                            #",
    "##############################",
  },
  {
    "##############################",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#   m  m     m  m     m      #",
    "#   k              e         #",
    "#                            #",
    "##############################",
  },
  {
    "##############################",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "# f   k   p    e   f         #",
    "#                            #",
    "##############################",
  },
  {
    "##############################",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#     m  m  m   m   m        #",
    "#     k f   e  f             #",
    "#                            #",
    "##############################",
  },
  {
    "##############################",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#   m  m  m  m   m  m   m    #",
    "#   k   p   e    p           #",
    "#                            #",
    "##############################",
  },

  // ---------- World 3: The Ice Caves ----------
  {
    "##############################",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#  iiiiiiiiiiiiiiiiiiiiii    #",
    "#  k                e        #",
    "#                            #",
    "##############################",
  },
  {
    "##############################",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#  iiiiiii  ###   iiiiiii    #",
    "#  k   #   # #   e   #       #",
    "#                            #",
    "##############################",
  },
  {
    "##############################",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#  iiiii  p   iii   gg e     #",
    "#  k                         #",
    "#                            #",
    "##############################",
  },
  {
    "##############################",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#  iiiii  m  m   iii         #",
    "#  k             e           #",
    "#                            #",
    "##############################",
  },
  {
    "##############################",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#  iiiii f   iii f   iii     #",
    "#  k                e        #",
    "#                            #",
    "##############################",
  },
  {
    "##############################",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#  iiiii  p   iii   e        #",
    "#  k  C                      #",
    "#                            #",
    "##############################",
  },
  {
    "##############################",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#  iiiiii   m   iiiii        #",
    "#  k   p   e   p             #",
    "#                            #",
    "##############################",
  },

  // ---------- World 4: The Spire ----------
  {
    "##############################",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#   1   A     2   B   e      #",
    "#   k                        #",
    "#                            #",
    "##############################",
  },
  {
    "##############################",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#   bbbbb   k   e            #",
    "#   C                        #",
    "#                            #",
    "##############################",
  },
  {
    "##############################",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#   1   A  bbb  2   B   e    #",
    "#   k   C                    #",
    "#                            #",
    "##############################",
  },
  {
    "##############################",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#   m  m   1   A   m  m      #",
    "#   k           e            #",
    "#                            #",
    "##############################",
  },
  {
    "##############################",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#   f iii 1 iii  A iii f     #",
    "#   k              e         #",
    "#                            #",
    "##############################",
  },
  {
    "##############################",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#   p   p   p   p   gg   e   #",
    "#   k                        #",
    "#                            #",
    "##############################",
  },
  {
    "##############################",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#       ###                  #",
    "#       k#    e              #",
    "#                            #",
    "##############################",
  },
  {
    "##############################",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#     m  m  m    ###         #",
    "#     k  #    #   e   #      #",
    "#                            #",
    "##############################",
  },
  {
    "##############################",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#                            #",
    "#   m  f 1 A p m 2 B m       #",
    "#   k iii  e  iii            #",
    "#                            #",
    "##############################",
  },
};

// Player start positions (tile coords) per level, per player
static const int8_t levelPStart[LEVELS][MAX_PLAYERS][2] = {
  {{2, 10}, {4, 10}, {6, 10}, {8, 10}},
  {{2, 10}, {4, 10}, {6, 10}, {8, 10}},
  {{2, 10}, {4, 10}, {6, 10}, {8, 10}},
  {{2, 10}, {4, 10}, {6, 10}, {8, 10}},
  {{2, 10}, {4, 10}, {6, 10}, {8, 10}},
  {{2, 10}, {4, 10}, {6, 10}, {8, 10}},
  {{2, 10}, {4, 10}, {6, 10}, {8, 10}},
  {{2, 10}, {4, 10}, {6, 10}, {8, 10}},
  {{2, 10}, {4, 10}, {6, 10}, {8, 10}},
  {{2, 10}, {4, 10}, {6, 10}, {8, 10}},
  {{2, 10}, {4, 10}, {6, 10}, {8, 10}},
  {{2, 10}, {4, 10}, {6, 10}, {8, 10}},
  {{2, 10}, {4, 10}, {6, 10}, {8, 10}},
  {{2, 10}, {4, 10}, {6, 10}, {8, 10}},
  {{2, 10}, {4, 10}, {6, 10}, {8, 10}},
  {{2, 10}, {4, 10}, {6, 10}, {8, 10}},
  {{2, 10}, {4, 10}, {6, 10}, {8, 10}},
  {{2, 10}, {4, 10}, {6, 10}, {8, 10}},
  {{2, 10}, {4, 10}, {6, 10}, {8, 10}},
  {{2, 10}, {4, 10}, {6, 10}, {8, 10}},
  {{2, 10}, {4, 10}, {6, 10}, {8, 10}},
  {{2, 10}, {4, 10}, {6, 10}, {8, 10}},
  {{2, 10}, {4, 10}, {6, 10}, {8, 10}},
  {{2, 10}, {4, 10}, {6, 10}, {8, 10}},
  {{2, 10}, {4, 10}, {6, 10}, {8, 10}},
  {{2, 10}, {4, 10}, {6, 10}, {8, 10}},
  {{2, 10}, {4, 10}, {6, 10}, {8, 10}},
  {{2, 10}, {4, 10}, {6, 10}, {8, 10}},
  {{2, 10}, {4, 10}, {6, 10}, {8, 10}},
  {{2, 10}, {4, 10}, {6, 10}, {8, 10}},
  {{2, 10}, {4, 10}, {6, 10}, {8, 10}},
  {{2, 10}, {4, 10}, {6, 10}, {8, 10}},
};

// Crate start positions (tile coords); -1 = no crate
static const int8_t levelCStart[LEVELS][MAX_CRATES][2] = {
  {{-1, -1}, {-1, -1}, {-1, -1}, {-1, -1}},
  {{-1, -1}, {-1, -1}, {-1, -1}, {-1, -1}},
  {{-1, -1}, {-1, -1}, {-1, -1}, {-1, -1}},
  {{7, 10}, {-1, -1}, {-1, -1}, {-1, -1}},
  {{-1, -1}, {-1, -1}, {-1, -1}, {-1, -1}},
  {{-1, -1}, {-1, -1}, {-1, -1}, {-1, -1}},
  {{-1, -1}, {-1, -1}, {-1, -1}, {-1, -1}},
  {{-1, -1}, {-1, -1}, {-1, -1}, {-1, -1}},
  {{-1, -1}, {-1, -1}, {-1, -1}, {-1, -1}},
  {{-1, -1}, {-1, -1}, {-1, -1}, {-1, -1}},
  {{-1, -1}, {-1, -1}, {-1, -1}, {-1, -1}},
  {{-1, -1}, {-1, -1}, {-1, -1}, {-1, -1}},
  {{-1, -1}, {-1, -1}, {-1, -1}, {-1, -1}},
  {{-1, -1}, {-1, -1}, {-1, -1}, {-1, -1}},
  {{-1, -1}, {-1, -1}, {-1, -1}, {-1, -1}},
  {{-1, -1}, {-1, -1}, {-1, -1}, {-1, -1}},
  {{-1, -1}, {-1, -1}, {-1, -1}, {-1, -1}},
  {{-1, -1}, {-1, -1}, {-1, -1}, {-1, -1}},
  {{-1, -1}, {-1, -1}, {-1, -1}, {-1, -1}},
  {{-1, -1}, {-1, -1}, {-1, -1}, {-1, -1}},
  {{-1, -1}, {-1, -1}, {-1, -1}, {-1, -1}},
  {{7, 10}, {-1, -1}, {-1, -1}, {-1, -1}},
  {{-1, -1}, {-1, -1}, {-1, -1}, {-1, -1}},
  {{7, 10}, {-1, -1}, {-1, -1}, {-1, -1}},
  {{-1, -1}, {-1, -1}, {-1, -1}, {-1, -1}},
  {{-1, -1}, {-1, -1}, {-1, -1}, {-1, -1}},
  {{-1, -1}, {-1, -1}, {-1, -1}, {-1, -1}},
  {{-1, -1}, {-1, -1}, {-1, -1}, {-1, -1}},
  {{-1, -1}, {-1, -1}, {-1, -1}, {-1, -1}},
  {{-1, -1}, {-1, -1}, {-1, -1}, {-1, -1}},
  {{-1, -1}, {-1, -1}, {-1, -1}, {-1, -1}},
  {{-1, -1}, {-1, -1}, {-1, -1}, {-1, -1}},
};

static const uint8_t levelCCount[LEVELS] = {
  0, 0, 0, 1, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 1, 0,
  0, 1, 1, 0, 0, 0,
};

static const int8_t levelKey[LEVELS][2] = {
  {8, 9}, {8, 9}, {3, 9}, {3, 9}, {2, 9}, {2, 9}, {2, 9}, {2, 9},
  {3, 9}, {2, 9}, {2, 9}, {2, 9}, {2, 9}, {2, 9}, {2, 9}, {2, 9},
  {2, 9}, {2, 9}, {2, 9}, {2, 9}, {2, 9}, {3, 8}, {2, 9}, {2, 9},
  {2, 9}, {2, 9}, {2, 9}, {2, 9}, {2, 9}, {2, 9}, {2, 9}, {2, 9},
};

static const int8_t levelExit[LEVELS][2] = {
  {18, 9}, {14, 9}, {18, 9}, {14, 9}, {12, 9}, {14, 9}, {18, 9}, {16, 9},
  {18, 9}, {18, 9}, {18, 9}, {18, 9}, {18, 9}, {18, 9}, {18, 9}, {18, 9},
  {18, 9}, {18, 9}, {18, 9}, {18, 9}, {18, 9}, {18, 9}, {18, 9}, {18, 9},
  {22, 9}, {18, 9}, {22, 9}, {18, 9}, {18, 9}, {18, 9}, {18, 9}, {18, 9},
};

static const char *levelNames[LEVELS] = {
  "First Steps", "Boost Up", "Plate Relay", "Crate Push", "Gap Jump",
  "Dual Plates", "High Key", "Together",
  "Moving Ride", "Wind Tunnel", "Ride & Reach", "Fan Gap", "Ride Across",
  "Fan Corridor", "Wind & Ride", "Factory Finale",
  "Slippery", "Ice & Stack", "Ice Plate", "Ice Ride", "Ice Wind",
  "Ice Crate", "Ice Finale",
  "Color Key", "Break Through", "Color & Break", "Color Ride", "Wind & Color",
  "Four Plates", "Grab Swing", "Grab Ride", "The Spire",
};

static const char *levelHints[LEVELS] = {
  "Find the key. Gather at the door.",
  "Stand on your partner for a boost.",
  "Hold a plate to open the gate.",
  "Push the crate onto the plate.",
  "Jump the gap together.",
  "Hold both plates at once.",
  "Stack up to reach the high key.",
  "Combine stacking, plates and gate.",
  "Ride the moving platform across.",
  "Use the fan to cross the gap.",
  "Stack on the moving platform.",
  "Fan pushes you across the gap.",
  "Time the moving platforms.",
  "Hold plate while fan blows.",
  "Moving platforms and fans.",
  "Everything so far combined.",
  "Ice is slippery — watch your footing.",
  "Stack on ice — it slides!",
  "Hold plate on slippery ground.",
  "Ride movers over ice.",
  "Fan pushes on ice — tricky!",
  "Push crate across ice to plate.",
  "Ice, plates and exit.",
  "Collect colored key 1, open door A.",
  "Push crate to break breakable blocks.",
  "Key 1 opens door A, break blocks.",
  "Ride movers to colored door.",
  "Fan on ice with colored doors.",
  "All four players hold plates.",
  "Grab partner to swing across.",
  "Grab and ride moving platform.",
  "All mechanics combined.",
};

static const char *worldNames[WORLDS] = {
  "The Basics", "The Factory", "The Ice Caves", "The Spire",
};

inline void Game::load(uint8_t n, bool keepDeaths) {
  uint16_t d = keepDeaths ? deaths : 0;
  *this = Game{};
  deaths = d;
  level = n < LEVELS ? n : 0;

  for (int y = 0; y < H; ++y) {
    const char *row = levelGrids[level][y];
    for (int x = 0; x < W; ++x) {
      char ch = row[x];
      Tile t = AIR;
      switch (ch) {
        case '#': t = WALL; break;
        case '*': t = SPIKE; break;
        case 'k': t = KEY; break;
        case 'e': t = EXIT; break;
        case 'p': t = PLATE; break;
        case 'g': t = GATE; break;
        case 'm': t = MOVING; break;
        case 'f': t = FAN; break;
        case 'i': t = ICE; break;
        case 'o': t = ONE_WAY; break;
        case 'b': t = BREAKABLE; break;
        case '1': t = CKEY1; break;
        case '2': t = CKEY2; break;
        case '3': t = CKEY3; break;
        case '4': t = CKEY4; break;
        case 'A': t = CDOOR1; break;
        case 'B': t = CDOOR2; break;
        case 'C': t = CDOOR3; break;
        case 'D': t = CDOOR4; break;
        default: t = AIR; break;
      }
      tiles[y][x] = t;
    }
  }

  playerCount = 2;
  for (int i = 0; i < MAX_PLAYERS; ++i) {
    players[i] = Body{};
    int8_t sx = levelPStart[level][i][0];
    int8_t sy = levelPStart[level][i][1];
    if (sx >= 0 && sy >= 0) {
      players[i].x = sx * TILE * FP;
      players[i].y = sy * TILE * FP;
      players[i].grounded = false;
    }
  }
  // Players starting on solid ground begin grounded so they can jump immediately.
  for (int i = 0; i < MAX_PLAYERS; ++i) {
    if (i >= playerCount) continue;
    int16_t px = players[i].x, py = players[i].y;
    if (terrain(px, py + PH * FP, PW * FP, 1)) players[i].grounded = true;
  }

  crateCount = 0;
  uint8_t cc = levelCCount[level];
  if (cc > MAX_CRATES) cc = MAX_CRATES;
  for (int i = 0; i < cc; ++i) {
    int8_t cx = levelCStart[level][i][0];
    int8_t cy = levelCStart[level][i][1];
    if (cx >= 0 && cy >= 0) crate(cx, cy);
  }

  key = false;
  for (int i = 0; i < 4; ++i) ckeys[i] = 0;
  gate = false;
  gateGrace = 0;
  ticks = 0;

  moverCount = 0;
  fanCount = 0;
  for (int y = 0; y < H && moverCount < MAX_MOVERS; ++y) {
    const char *row = levelGrids[level][y];
    for (int x = 0; x < W && moverCount < MAX_MOVERS; ++x) {
      if (row[x] == 'm') {
        auto &mp = movers[moverCount++];
        mp.startX = x * TILE * FP;
        mp.startY = y * TILE * FP;
        mp.x = mp.startX;
        mp.y = mp.startY;
        mp.w = 2;
        mp.dx = 1;
        mp.range = 4 * TILE * FP;
        mp.traveled = 0;
      }
    }
  }
  for (int y = 0; y < H && fanCount < MAX_FANS; ++y) {
    const char *row = levelGrids[level][y];
    for (int x = 0; x < W && fanCount < MAX_FANS; ++x) {
      if (row[x] == 'f') {
        auto &fn = fans[fanCount++];
        fn.x = x * TILE * FP;
        fn.y = y * TILE * FP;
        fn.w = 1;
        fn.h = 1;
        fn.dirX = 1;
        fn.dirY = 0;
        fn.strength = 24;
      }
    }
  }
}

inline const char *Game::name(int i) { return levelNames[i % LEVELS]; }
inline const char *Game::hint(int i) { return levelHints[i % LEVELS]; }
inline const char *Game::worldName(int w) { return worldNames[w % WORLDS]; }

struct Session;

} // namespace PocketPartners