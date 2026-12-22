#pragma once
#include "SpriteAsset.h"
#include <esp_heap_caps.h>
#include <cstring>

// One active scene. Keep only immutable background pixels, never composited sprites.
// Allocate 16 scanlines at a time so a large contiguous framebuffer isn't required.
template<unsigned Width, unsigned Height>
class BackgroundCache {
  static constexpr unsigned Rows = 16;
  static constexpr unsigned Bytes = Width * Rows * sizeof(uint16_t);
  static constexpr unsigned Reserve = 64 * 1024;
  static constexpr unsigned Caps = MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT;

  struct Block {
    uint16_t *pixels;
    uint16_t ready;
  };
  Block blocks[(Height + Rows - 1) / Rows] = {};
  const SpriteAsset *source = nullptr;
  bool full = false;

 public:
  void clear() {
    for (Block &block : blocks) {
      if (block.pixels) heap_caps_free(block.pixels);
      block = {};
    }
    source = nullptr;
    full = false;
  }

  void select(const SpriteAsset *asset) {
    if (asset == source) return;
    clear();
    if (asset && asset->bpp == SPRITE_RLE_8 &&
        asset->sheetWidth == Width && asset->sheetHeight == Height) {
      source = asset;
    }
  }

  void draw(const SpriteAsset *asset, uint32_t x, uint16_t y,
            uint16_t width, uint16_t *dest) {
    if (asset != source || y >= Height || x >= Width || width > Width - x) {
      spriteAssetRow(asset, x, y, width, dest);
      return;
    }

    Block &block = blocks[y / Rows];
    const unsigned index = y % Rows;
    const uint16_t bit = 1u << index;
    if (!(block.ready & bit)) {
      // A one-off full repaint shouldn't populate the cache. Admit rows on
      // partial redraws, then reuse them on both partial and full repaints.
      if (width == Width || (full && !block.pixels)) {
        spriteAssetRow(asset, x, y, width, dest);
        return;
      }
      if (!block.pixels) {
        if (heap_caps_get_free_size(Caps) >= Reserve + Bytes &&
            heap_caps_get_largest_free_block(Caps) >= Bytes) {
          block.pixels = static_cast<uint16_t *>(heap_caps_malloc(Bytes, Caps));
        }
        if (!block.pixels) {
          full = true;  // Avoid retrying on every scanline until the next scene.
          spriteAssetRow(asset, x, y, width, dest);
          return;
        }
      }
      spriteAssetRow(asset, 0, y, Width, block.pixels + index * Width);
      block.ready |= bit;
    }
    std::memcpy(dest, block.pixels + index * Width + x, width * sizeof(uint16_t));
  }
};
