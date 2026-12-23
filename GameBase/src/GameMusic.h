#pragma once
#include "GameSceneIds.h"
#include "GameScores.h"

namespace GameMusic {
constexpr uint8_t previewBit = 128;
constexpr uint32_t delayMs = 600;
struct Theme {
  const Note *notes;
  unsigned count;
  uint32_t previewMs;
};
template<unsigned N>
inline Theme theme(const Note (&notes)[N], uint32_t previewMs) {
  return {notes, N, previewMs};
}
inline Theme lookup(int scene) {
  switch (scene) {
    case SCENE_ACORN_CATCH: return theme(Acorn, 8000);
    case SCENE_TIC_TAC_TOE: return theme(Tic, 7000);
    case SCENE_WHACK_A_MOLE: return theme(Hunt, 7560);
    case SCENE_CAT_BUS_CROSS: return theme(HomeChorus::score, 7400);
    case SCENE_SLIDE_PUZZLE: return theme(Slide, 5714);
    case SCENE_CONNECT_FOUR: return theme(Four, 5714);
    case SCENE_FOREST_DESCENT: return theme(Descent, 7200);
    default: return {nullptr, 0, 0};
  }
}

// Only the audio task advances this cursor. A card preview plays once,
// while the matching game starts at the beginning and loops.
class Player {
  Theme track{};
  uint8_t current = 0;
  unsigned index = 0;
  uint32_t last = 0, elapsed = 0, remaining = 0, wait = 0;
  bool advancing = false;
 public:
  uint16_t tick(uint32_t now, uint8_t request, bool audible, bool high) {
    if (current != request) {
      current = request;
      track = lookup(current & ~previewBit);
      index = elapsed = 0;
      remaining = track.previewMs;
      wait = current & previewBit ? delayMs : 0;
      last = now;
      advancing = false;
    }
    if (!track.count) return 0;
    uint32_t delta = now - last;
    last = now;
    if (delta < wait) {
      wait -= delta;
      return 0;
    }
    delta -= wait;
    wait = 0;
    if (!advancing) delta = 0;
    advancing = audible;
    if (current & previewBit) {
      if (delta >= remaining) {
        track.count = 0;
        return 0;
      }
      remaining -= delta;
    }
    elapsed += delta;
    if (!audible) return 0;
    // Include a short break at each loop seam.
    while (true) {
      uint32_t length = index == track.count ? 600 : track.notes[index].ms;
      if (elapsed < length) break;
      elapsed -= length;
      if (++index > track.count) index = 0;
    }
    if (index == track.count) return 0;
    const Note &n = track.notes[index];
    uint32_t gap = n.ms < 108 ? n.ms / 12 : 9;
    if (elapsed >= n.ms - gap) return 0;
    return high ? n.hz : (n.hz + 1) / 2;
  }
};
}
