#pragma once
#include "PlayArt.h"

// The Play picker has its own buttons. Drags never turn a page or start a game.
class PlayCarousel {
 public:
  enum Action { None, Previous, Next, Start, Back };
  static constexpr int left = 42, top = 68;
  int index = 0;
  int scene() const { return PlayArt::scenes[index]; }

  void open(uint32_t now) {
    pending = phase = frame = 0;
    pressed = None;
    startPending = false;
    lastFrame = now;
  }

  static Action button(int x, int y) {
    if (y >= 103 && y < 176) {
      if (x < left) return Previous;
      if (x >= left + PlayArt::width) return Next;
    }
    // Leave a dead zone between the two padded touch targets.
    if (y >= 248 && y < 312) {
      if (x >= 5 && x < 116) return Back;
      if (x >= 124 && x < 235) return Start;
    }
    return None;
  }

  Action contact(bool down, bool wasDown, bool valid, int x, int y) {
    if (down) {
      if (!wasDown) pressed = valid ? button(x,y) : None;
      else if (valid && button(x,y) != pressed) pressed = None;
      return None;
    }
    Action result = pressed;
    pressed = None;
    return result;
  }

  bool turning() const { return phase || pending; }
  void step(int direction) {
    startPending = false;
    pending += direction;
  }

  // Remember a short Home press during the slide, then launch the incoming card.
  bool shouldStart(bool homePressed, Action action) {
    if (homePressed || action == Start) startPending = true;
    if (!startPending || turning()) return false;
    startPending = false;
    return true;
  }

  // Return the portion to refresh. Only the card moves during a page turn.
  enum Refresh { Idle, Animate, Slide, Selected };
  Refresh tick(uint32_t now) {
    if (turning()) {
      int dir = phase ? (phase > 0 ? 1 : -1) : (pending > 0 ? 1 : -1);
      phase += dir;
      if (abs(phase) < 4) return Slide;
      index = neighbor(dir);
      pending -= dir;
      phase = frame = 0;
      lastFrame = now;
      return Selected;
    }
    if (now-lastFrame < 160) return Idle;
    lastFrame = now;
    frame = (frame+1)%PlayArt::frames;
    return Animate;
  }

  // Writes a full 240-pixel scanline or just the 156-pixel preview.
  void row(int y, uint16_t *out, bool full) const {
    using namespace PlayArt;
    if (full) decode(base[y],out,0,240);
    if (y >= top && y < top+height) {
      uint16_t *dst = full ? out+left : out;
      const int shift = abs(phase)*width/4;
      const int sy = y-top;
      int current = (index*frames+frame)*height+sy;
      decode(cards[current],dst+(phase<0 ? shift : 0),phase>0 ? shift : 0,width-shift);
      if (shift) {
        int incoming = neighbor(phase>0 ? 1 : -1)*frames*height+sy;
        decode(cards[incoming],dst+(phase>0 ? width-shift : 0),phase<0 ? width-shift : 0,shift);
      }
    }
    if (full && y>=230 && y<=238) {
      // Show a sliding window when the library exceeds seven games.
      int visible = count < 7 ? count : 7;
      int first = index - visible/2;
      if (first > count-visible) first = count-visible;
      if (first < 0) first = 0;
      int dy = y-234;
      for (int i=first;i<first+visible;i++) {
        int cx = 120+(2*(i-first)-visible+1)*6;
        int radius = i==index ? 4 : 2;
        for (int dx=-radius;dx<=radius;dx++)
          if (dx*dx+dy*dy<=radius*radius) out[cx+dx] = i==index ? 0xfe6a : 0xffdb;
      }
    }
  }

 private:
  Action pressed = None;
  bool startPending = false;
  int pending = 0, phase = 0, frame = 0;
  uint32_t lastFrame = 0;
  int neighbor(int dir) const { return (index+dir+PlayArt::count)%PlayArt::count; }
  // References point to earlier rows, at most five ancestors deep.
  // Apply the oldest row first, then patch just the changed spans.
  static void decode(uint16_t offset, uint16_t *dst, int skip, int len) {
    const uint8_t *stack[6];
    int depth = 0;
    while (true) {
      const uint8_t *row = PlayArt::runs + 2u*offset;
      stack[depth++] = row;
      if (!row[0] && row[1] >= skip+len) break;
      offset = row[2] | (row[3]<<8);
    }
    while (depth) {
      const uint8_t *row = stack[--depth];
      int x = row[0], stop = row[1];
      if (stop > skip+len) stop = skip+len;
      for (const uint8_t *run=row+4; x<stop; run+=2) {
        int end = x + run[0];
        if (end > stop) end=stop;
        uint16_t color = PlayArt::palette[run[1]];
        if (x<skip) x = end<skip ? end : skip;
        while (x<end) dst[x++ - skip]=color;
      }
    }
  }
};
