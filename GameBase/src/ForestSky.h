#pragma once

#include <Arduino.h>
#include "SpriteSheet.h"
#include "image_pet_forest.h"

// Evening and night versions of the home forest, made by recolouring its
// palette in RAM rather than storing more images. The whole scene is dimmed
// and cooled, and the sky gets a top-to-bottom gradient (plus stars at night)
// painted per row by decorateRow().

enum ForestSkyPeriod : uint8_t {
  FOREST_SKY_DAY,
  FOREST_SKY_EVENING,
  FOREST_SKY_NIGHT,
};

#define FOREST_EVENING_HOUR 17
#define FOREST_NIGHT_HOUR 19
#define FOREST_MORNING_HOUR 6

// Palette indices in image_pet_forest.h. The main sky colour only occurs in
// rows 0-78; colour 1 is shared by the clouds and the house walls.
#define FOREST_SKY_INDEX 0
#define FOREST_CLOUD_INDEX 1
#define FOREST_CLOUD_SHADE_INDEX 2
#define FOREST_HORIZON_INDEX 9
#define FOREST_SKY_ROWS 79

inline ForestSkyPeriod forestSkyPeriodForHour(uint8_t hour) {
  if (hour >= FOREST_NIGHT_HOUR || hour < FOREST_MORNING_HOUR) return FOREST_SKY_NIGHT;
  if (hour >= FOREST_EVENING_HOUR) return FOREST_SKY_EVENING;
  return FOREST_SKY_DAY;
}

struct ForestRgb {
  uint8_t r, g, b;
};
struct ForestStar {
  uint8_t x, y;
};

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
  static const SpriteAsset *asset(ForestSkyPeriod period) {
    if (period == FOREST_SKY_DAY) return &pet_forest;
    Variant &v = variant(period);
    return &v.asset;
  }

  // Replaces the sky colour in a decoded background row with the gradient
  // (and stars at night). Day rows are left untouched.
  static void decorateRow(ForestSkyPeriod period, uint16_t x, uint16_t y, uint16_t width,
                          uint16_t *dest) {
    if (period == FOREST_SKY_DAY || y >= FOREST_SKY_ROWS) return;
    Variant &v = variant(period);
    const uint16_t sky = v.palette[FOREST_SKY_INDEX];
    const Rgb &top = period == FOREST_SKY_NIGHT ? kForestNightTop : kForestEveningTop;
    const Rgb &bottom = period == FOREST_SKY_NIGHT ? kForestNightBottom : kForestEveningBottom;
    const uint16_t gradient = pack(mix(top, bottom, y * 255 / (FOREST_SKY_ROWS - 1)));

    if (period == FOREST_SKY_NIGHT) {
      const uint16_t starCore = pack(kForestStar);
      const uint16_t starGlow = pack(mix(unpack(gradient), kForestStar, 115));
      for (const ForestStar &s : kForestStars) {
        int16_t dy = (int16_t)y - s.y;
        if (dy < -1 || dy > 1) continue;
        for (int16_t dx = -1; dx <= 1; ++dx) {
          if (dy != 0 && dx != 0) continue;
          int16_t px = (int16_t)s.x + dx - (int16_t)x;
          if (px < 0 || px >= (int16_t)width || dest[px] != sky) continue;
          dest[px] = (dx == 0 && dy == 0) ? starCore : starGlow;
        }
      }
    }
    for (uint16_t i = 0; i < width; ++i) {
      if (dest[i] == sky) dest[i] = gradient;
    }
  }

 private:
  typedef ForestRgb Rgb;
  struct Variant {
    uint16_t palette[PET_FOREST_PALETTE_COUNT];
    SpriteAsset asset;
    bool ready;
  };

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
  // Darken to `light`/255, then pull `amount`/255 toward the tint.
  static Rgb tone(const Rgb &c, int light, const Rgb &tint, int amount) {
    Rgb dark = {(uint8_t)(c.r * light / 255), (uint8_t)(c.g * light / 255),
                (uint8_t)(c.b * light / 255)};
    return mix(dark, tint, amount);
  }

  static Variant &variant(ForestSkyPeriod period) {
    static Variant evening = {};
    static Variant night = {};
    Variant &v = period == FOREST_SKY_NIGHT ? night : evening;
    if (!v.ready) build(period, v);
    return v;
  }

  static void build(ForestSkyPeriod period, Variant &v) {
    const bool isNight = period == FOREST_SKY_NIGHT;
    for (uint16_t i = 0; i < PET_FOREST_PALETTE_COUNT; ++i) {
      Rgb c = unpack(pgm_read_word(&pet_forestPalette[i]));
      v.palette[i] = pack(isNight ? tone(c, 107, kForestNightTint, 77) : tone(c, 209, kForestEveningTint, 56));
    }
    Rgb cloud = unpack(pgm_read_word(&pet_forestPalette[FOREST_CLOUD_INDEX]));
    if (isNight) {
      v.palette[FOREST_HORIZON_INDEX] = pack({52, 70, 122});
      v.palette[FOREST_CLOUD_SHADE_INDEX] = pack({88, 98, 140});
      v.palette[FOREST_CLOUD_INDEX] = pack({150, 158, 196});
    } else {
      v.palette[FOREST_HORIZON_INDEX] = pack({250, 196, 150});
      v.palette[FOREST_CLOUD_SHADE_INDEX] = pack({236, 170, 170});
      v.palette[FOREST_CLOUD_INDEX] = pack(tone(cloud, 242, {255, 190, 170}, 89));
    }
    // decorateRow() finds sky pixels by colour, so the sky entry must be unique.
    uint16_t sky = v.palette[FOREST_SKY_INDEX];
    for (bool clash = true; clash;) {
      clash = false;
      for (uint16_t i = 1; i < PET_FOREST_PALETTE_COUNT; ++i) {
        if (v.palette[i] == sky) {
          sky ^= 1;
          clash = true;
          break;
        }
      }
    }
    v.palette[FOREST_SKY_INDEX] = sky;
    v.asset = pet_forest;
    v.asset.palette = v.palette;
    v.ready = true;
  }
};
