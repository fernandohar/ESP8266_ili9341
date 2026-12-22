#ifndef _SPRITEASSET_H_
#define _SPRITEASSET_H_

#include <Arduino.h>
#include <pgmspace.h>

enum SpriteBpp : uint8_t {
  SPRITE_BPP_4 = 4,
  SPRITE_BPP_8 = 8,
  SPRITE_BPP_16 = 16,
  SPRITE_RLE_8 = 0x88,
};

struct SpriteBitmapRegion {
  uint16_t x;
  uint16_t y;
  uint16_t width;
  uint16_t height;
};

struct SpriteAsset {
  uint8_t bpp;
  uint16_t sheetWidth;
  uint16_t sheetHeight;
  uint16_t paletteCount;
  const uint16_t *palette;
  const void *pixels;
  const uint8_t *mask;
};

static inline uint8_t spriteAssetMaskBit(const SpriteAsset *asset, uint16_t sheetX, uint16_t sheetY) {
  if (!asset->mask) return 1;  // Fully opaque.
  uint16_t sheetBw = (asset->sheetWidth + 7) / 8;
  uint8_t maskByte =
      pgm_read_byte(asset->mask + (uint32_t)sheetY * sheetBw + (sheetX >> 3));
  return maskByte & (0x80 >> (sheetX & 7));
}

// Each row starts at a little-endian byte offset from the pixel array.
// A run holds its exclusive end X and palette index. Skip whole runs when
// restoring a dirty rectangle, without decoding any preceding rows.
static inline const uint8_t *spriteRowRun(const SpriteAsset *asset, uint16_t x, uint16_t y) {
  const uint8_t *data = (const uint8_t *)asset->pixels;
  const uint8_t *entry = data + 2u * y;
  const uint8_t *run = data + (pgm_read_byte(entry) | (pgm_read_byte(entry + 1) << 8));
  while (pgm_read_byte(run) <= x) run += 2;
  return run;
}

static inline uint16_t spriteAssetPixelRgb565(const SpriteAsset *asset, uint16_t sheetX,
                                              uint16_t sheetY) {
  uint32_t idx = (uint32_t)sheetY * asset->sheetWidth + sheetX;

  if (asset->bpp == SPRITE_RLE_8) {
    const uint8_t *run = spriteRowRun(asset, sheetX, sheetY);
    return pgm_read_word_far(asset->palette + pgm_read_byte(run + 1));
  }

  if (asset->bpp == SPRITE_BPP_16) {
    const uint16_t *pixels = (const uint16_t *)asset->pixels;
    return pgm_read_word_far(pixels + idx);
  }

  if (asset->bpp == SPRITE_BPP_8) {
    const uint8_t *pixels = (const uint8_t *)asset->pixels;
    uint8_t palIdx = pgm_read_byte(pixels + idx);
    return pgm_read_word_far(asset->palette + palIdx);
  }

  // 4 bpp: two pixels per byte, high nibble first (even column).
  const uint8_t *pixels = (const uint8_t *)asset->pixels;
  uint32_t byteIdx = idx >> 1;
  uint8_t byte = pgm_read_byte(pixels + byteIdx);
  uint8_t nibble = (idx & 1) ? (byte & 0x0F) : (byte >> 4);
  return pgm_read_word_far(asset->palette + nibble);
}

// Decode directly into the renderer's scanline buffer, wrapping at the sheet edge.
static inline void spriteAssetRow(const SpriteAsset *asset, uint32_t x, uint16_t y,
                                  uint16_t width, uint16_t *dest) {
  x %= asset->sheetWidth;
  y %= asset->sheetHeight;
  while (width) {
    uint16_t count = asset->sheetWidth - x;
    if (count > width) count = width;
    width -= count;
    const uint16_t stop = x + count;
    if (asset->bpp == SPRITE_RLE_8) {
      const uint8_t *run = spriteRowRun(asset, x, y);
      while (x < stop) {
        uint16_t end = pgm_read_byte(run);
        if (end > stop) end = stop;
        uint16_t color = pgm_read_word_far(asset->palette + pgm_read_byte(run + 1));
        while (x < end) {
          *dest++ = color;
          ++x;
        }
        run += 2;
      }
    } else {
      while (x < stop) *dest++ = spriteAssetPixelRgb565(asset, x++, y);
    }
    x = 0;
  }
}

static inline uint16_t spriteAssetPixelRgb565Flipped(const SpriteAsset *asset, uint16_t sheetX,
                                                     uint16_t sheetY, uint16_t regionWidth,
                                                     uint16_t localX) {
  uint16_t srcCol = regionWidth - 1 - localX;
  return spriteAssetPixelRgb565(asset, sheetX - localX + srcCol, sheetY);
}

#endif
