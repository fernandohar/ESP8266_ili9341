#pragma once
#include <stdint.h>

// Fixed 20 Hz simulation. World coordinates grow downwards. Only the camera
// moves while Mei is standing still, so landing tests never depend on scrolling.
struct ForestRun {
  enum Kind { Wood, Moss, Cracked, Splitting, Stump, Floor };
  enum Event { Running, PickedUp, Snapped, Missed, Escaped };
  struct Branch {
    int x;
    Kind kind;
    bool blockRight, broken, acorn;
    int left() const { return x + (kind == Stump && !blockRight ? 34 : 0); }
    int right() const { return x + width - (kind == Stump && blockRight ? 34 : 0); }
  };
  static constexpr int width = 128, gap = 76, breakTicks = 24;
  Branch path[31];
  int total, lives, nuts, last, standing, x, feet, camera, vy, age, ticks;
  float vx, position;
  bool hard;

  void start(bool difficult, uint32_t seed) {
    hard = difficult;
    total = hard ? 30 : 15;
    lives = 3;
    nuts = last = 0;
    // Hard routes use four-branch groups. Approach the stump from the
    // blocked end, cross it, then double back along the branch underneath.
    int side = seed & 1 ? 98 : 14;
    for (int i = 0; i < total; ++i) {
      seed = seed * 1664525u + 1013904223u;
      bool middle = i && path[i-1].x != 56 && (seed >> 30) == 0;
      Branch &b = path[i];
      b = {side, Wood, false, false, i % 3 == 2};
      if (!hard || i == 0) {
        if (middle) b.x = 56;
        else side = 112 - side;
      } else if (i % 4 == 1) {
        b.kind = Moss;
        if (middle) b.x = 56;
        else side = 112 - side;
      } else if (i % 4 == 2) {
        b.kind = Cracked;
        side = 112 - side;
      } else if (i % 4 == 3) {
        b.kind = Stump;
        b.blockRight = side == 14;
      } else {
        // Extend past the open end so dropping straight down is safe.
        b.x = side == 14 ? 4 : 108;
        side = 112 - side;
      }
    }
    path[total] = {0, Floor, false, false, false};
    respawn();
  }

  void respawn() {
    standing = last;
    feet = last * gap;
    // Keep the next landing (206 + 76) fully visible, even on a retry.
    camera = feet - 206;
    position = x = path[last].x + width / 2;
    vx = vy = age = ticks = 0;
    path[last].broken = false;
  }

  Event step(int dir) {
    ++ticks;
    camera += hard ? 2 + (ticks % 3 < last / 10) : 2;
    bool sliding = standing >= 0 && path[standing].kind == Moss;
    if (sliding) {
      // At full speed braking takes nine ticks. Releasing coasts farther.
      if (dir) vx += dir * (vx * dir < 0 ? 0.7f : 1.25f);
      else if (vx > 0.4f) vx -= 0.4f;
      else if (vx < -0.4f) vx += 0.4f;
      else vx = 0;
      if (vx > 6) vx = 6;
      if (vx < -6) vx = -6;
    } else vx = dir * 5;
    position += vx;
    if (position < 12) position = 12;
    if (position > 228) position = 228;
    x = int(position);
    Event event = Running;
    if (standing >= 0) {
      Branch &b = path[standing];
      if (b.kind == Stump && (b.blockRight ? x > b.right() : x < b.left())) {
        position = x = b.blockRight ? b.right() : b.left();
        vx = 0;
      }
      if (x < b.x || x >= b.x + width) standing = -1;
      else if (b.kind == Cracked && ++age >= breakTicks) {
        b.broken = true;
        standing = -1;
        event = Snapped;
      }
    }
    if (standing < 0) {
      int next = feet / gap + 1;
      if (vy < 10) vy += 2;
      feet += vy;
      if (feet - camera >= 320) { --lives; return Missed; }
      if (next <= total && feet >= next * gap) {
        Branch &b = path[next];
        if (next == total || (x >= b.x && x < b.x + width)) {
          feet = next * gap;
          standing = last = next;
          age = vy = 0;
          if (b.kind == Stump) {
            if (x < b.left()) position = x = b.left();
            if (x > b.right()) position = x = b.right();
          }
        }
      }
    }
    if (feet - camera < 64) {
      --lives;
      return Missed;
    }
    if (standing == total) return Escaped;
    if (standing >= 0) {
      Branch &b = path[standing];
      if (b.acorn && x >= b.x + 50 && x <= b.x + 78) {
        b.acorn = false;
        ++nuts;
        return PickedUp;
      }
    }
    return event;
  }
};
