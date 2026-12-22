#pragma once

#include <Arduino.h>
#include "SpriteSheet.h"
#include "image_pet_forest.h"

// Evening and night versions of the home forest, made by recolouring its
// palette in RAM rather than storing more images. The whole scene is dimmed
// and cooled, and the sky gets a top-to-bottom gradient (plus stars at night)
// painted per row by decorateRow(). Looks blend gradually through the day
// (see kForestSkyKeys), in FOREST_SKY_LEVELS steps per transition.

#define FOREST_SKY_LEVELS 16

// Palette indices in image_pet_forest.h. The main sky colour only occurs in
// rows 0-78; colour 1 is shared by the clouds and the house walls.
#define FOREST_SKY_INDEX 0
#define FOREST_CLOUD_INDEX 1
#define FOREST_CLOUD_SHADE_INDEX 2
#define FOREST_HORIZON_INDEX 9
#define FOREST_SKY_ROWS 79

// How much of the evening and night looks to mix in, each 0..FOREST_SKY_LEVELS;
// whatever is left over is the plain daytime forest.
struct ForestSkyMix {
  uint8_t evening;
  uint8_t night;

  bool operator==(const ForestSkyMix &o) const { return evening == o.evening && night == o.night; }
  bool operator!=(const ForestSkyMix &o) const { return !(*this == o); }
  bool isDay() const { return evening == 0 && night == 0; }
};

struct ForestSkyKey {
  uint16_t minute;  // minute of the day
  uint8_t evening;
  uint8_t night;
};

// The look at each key minute; in between, colours blend linearly. Sunset
// glows from 16:30, deepens into night 18:30-19:30, and the night fades
// through a sunrise back to day 5:00-7:00.
static const ForestSkyKey kForestSkyKeys[] = {
    {0, 0, FOREST_SKY_LEVELS},
    {5 * 60, 0, FOREST_SKY_LEVELS},
    {6 * 60, FOREST_SKY_LEVELS, 0},
    {7 * 60, 0, 0},
    {16 * 60 + 30, 0, 0},
    {17 * 60 + 30, FOREST_SKY_LEVELS, 0},
    {18 * 60 + 30, FOREST_SKY_LEVELS, 0},
    {19 * 60 + 30, 0, FOREST_SKY_LEVELS},
    {24 * 60, 0, FOREST_SKY_LEVELS},
};

struct ForestRgb {
  uint8_t r, g, b;
};
struct ForestStar {
  uint8_t x, y;
};

static const ForestRgb kForestDaySky = {132, 199, 222};
static const ForestRgb kForestEveningTint = {120, 70, 110};
static const ForestRgb kForestEveningTop = {92, 96, 170};
static const ForestRgb kForestEveningBottom = {248, 170, 140};
static const ForestRgb kForestNightTint = {16, 26, 70};
static const ForestRgb kForestNightTop = {10, 16, 46};
static const ForestRgb kForestNightBottom = {40, 56, 112};
static const ForestRgb kForestStar = {255, 250, 210};
// Only drawn where the pixel is open sky, so stars never land on a cloud or tree.
static const ForestStar kForestStars[] = {{18, 10}, {52, 6},  {88, 16},  {130, 4},  {166, 14},
                                          {206, 22}, {232, 8}, {34, 34},  {110, 40}, {150, 30},
                                          {196, 46}, {70, 58}, {226, 60}, {12, 70},  {176, 66}};

class ForestSky {
 public:
  static ForestSkyMix mixAt(uint16_t minuteOfDay) {
    const uint8_t count = sizeof(kForestSkyKeys) / sizeof(kForestSkyKeys[0]);
    for (uint8_t i = 1; i < count; ++i) {
      const ForestSkyKey &a = kForestSkyKeys[i - 1];
      const ForestSkyKey &b = kForestSkyKeys[i];
      if (minuteOfDay >= b.minute) continue;
      int span = b.minute - a.minute;
      int at = minuteOfDay - a.minute;
      return {lerpLevel(a.evening, b.evening, at, span), lerpLevel(a.night, b.night, at, span)};
    }
    return {kForestSkyKeys[count - 1].evening, kForestSkyKeys[count - 1].night};
  }

  // Recolours the forest for `mix` and returns the asset to draw. The palette
  // lives in one RAM buffer, so callers must drop any cached background rows.
  static const SpriteAsset *apply(ForestSkyMix mix) {
    State &s = state();
    s.mix = mix;
    if (mix.isDay()) return &pet_forest;

    for (uint16_t i = 0; i < PET_FOREST_PALETTE_COUNT; ++i) {
      Rgb day = unpack(pgm_read_word(&pet_forestPalette[i]));
      s.palette[i] = pack(blend(day, eveningColor(i, day), nightColor(i, day), mix));
    }
    // decorateRow() finds sky pixels by colour, so the sky entry must be unique.
    uint16_t sky = s.palette[FOREST_SKY_INDEX];
    for (bool clash = true; clash;) {
      clash = false;
      for (uint16_t i = 1; i < PET_FOREST_PALETTE_COUNT; ++i) {
        if (s.palette[i] == sky) {
          sky ^= 1;
          clash = true;
          break;
        }
      }
    }
    s.palette[FOREST_SKY_INDEX] = sky;
    s.top = blend(kForestDaySky, kForestEveningTop, kForestNightTop, mix);
    s.bottom = blend(kForestDaySky, kForestEveningBottom, kForestNightBottom, mix);
    s.asset = pet_forest;
    s.asset.palette = s.palette;
    return &s.asset;
  }

  // Replaces the sky colour in a decoded background row with the gradient,
  // and the stars as night falls. Daytime rows are left untouched.
  static void decorateRow(uint16_t x, uint16_t y, uint16_t width, uint16_t *dest) {
    State &s = state();
    if (s.mix.isDay() || y >= FOREST_SKY_ROWS) return;
    const uint16_t sky = s.palette[FOREST_SKY_INDEX];
    const Rgb shade = mix(s.top, s.bottom, y * 255 / (FOREST_SKY_ROWS - 1));
    const uint16_t gradient = pack(shade);

    if (s.mix.night) {
      const int glow = 255 * s.mix.night / FOREST_SKY_LEVELS;
      const uint16_t starCore = pack(mix(shade, kForestStar, glow));
      const uint16_t starHalo = pack(mix(shade, kForestStar, glow * 115 / 255));
      for (const ForestStar &star : kForestStars) {
        int16_t dy = (int16_t)y - star.y;
        if (dy < -1 || dy > 1) continue;
        for (int16_t dx = -1; dx <= 1; ++dx) {
          if (dy != 0 && dx != 0) continue;
          int16_t px = (int16_t)star.x + dx - (int16_t)x;
          if (px < 0 || px >= (int16_t)width || dest[px] != sky) continue;
          dest[px] = (dx == 0 && dy == 0) ? starCore : starHalo;
        }
      }
    }
    for (uint16_t i = 0; i < width; ++i) {
      if (dest[i] == sky) dest[i] = gradient;
    }
  }

 private:
  typedef ForestRgb Rgb;
  struct State {
    ForestSkyMix mix;
    uint16_t palette[PET_FOREST_PALETTE_COUNT];
    Rgb top, bottom;
    SpriteAsset asset;
  };

  static State &state() {
    static State s = {};
    return s;
  }

  static uint8_t lerpLevel(uint8_t a, uint8_t b, int at, int span) {
    return (uint8_t)(a + ((b - a) * at + (b > a ? span / 2 : -span / 2)) / span);
  }

  static Rgb unpack(uint16_t c) {
    uint8_t r = (c >> 11) & 31, g = (c >> 5) & 63, b = c & 31;
    return {(uint8_t)(r << 3 | r >> 2), (uint8_t)(g << 2 | g >> 4), (uint8_t)(b << 3 | b >> 2)};
  }
  static uint16_t pack(const Rgb &c) {
    return ((c.r & 0xF8) << 8) | ((c.g & 0xFC) << 3) | (c.b >> 3);
  }
  // t is 0..255 from a to b.
  static Rgb mix(const Rgb &a, const Rgb &b, int t) {
    return {(uint8_t)(a.r + ((b.r - a.r) * t) / 255), (uint8_t)(a.g + ((b.g - a.g) * t) / 255),
            (uint8_t)(a.b + ((b.b - a.b) * t) / 255)};
  }
  static Rgb blend(const Rgb &day, const Rgb &evening, const Rgb &night, ForestSkyMix m) {
    int d = FOREST_SKY_LEVELS - m.evening - m.night;
    return {(uint8_t)((day.r * d + evening.r * m.evening + night.r * m.night) / FOREST_SKY_LEVELS),
            (uint8_t)((day.g * d + evening.g * m.evening + night.g * m.night) / FOREST_SKY_LEVELS),
            (uint8_t)((day.b * d + evening.b * m.evening + night.b * m.night) / FOREST_SKY_LEVELS)};
  }
  // Darken to `light`/255, then pull `amount`/255 toward the tint.
  static Rgb tone(const Rgb &c, int light, const Rgb &tint, int amount) {
    Rgb dark = {(uint8_t)(c.r * light / 255), (uint8_t)(c.g * light / 255),
                (uint8_t)(c.b * light / 255)};
    return mix(dark, tint, amount);
  }

  static Rgb eveningColor(uint16_t index, const Rgb &day) {
    switch (index) {
      case FOREST_HORIZON_INDEX: return {250, 196, 150};
      case FOREST_CLOUD_SHADE_INDEX: return {236, 170, 170};
      case FOREST_CLOUD_INDEX: return tone(day, 242, {255, 190, 170}, 89);
      default: return tone(day, 209, kForestEveningTint, 56);
    }
  }
  static Rgb nightColor(uint16_t index, const Rgb &day) {
    switch (index) {
      case FOREST_HORIZON_INDEX: return {52, 70, 122};
      case FOREST_CLOUD_SHADE_INDEX: return {88, 98, 140};
      case FOREST_CLOUD_INDEX: return {150, 158, 196};
      default: return tone(day, 107, kForestNightTint, 77);
    }
  }
};
