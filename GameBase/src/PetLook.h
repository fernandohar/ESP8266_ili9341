#ifndef _PETLOOK_H_
#define _PETLOOK_H_

#include <Arduino.h>
#include "PetTotoroState.h"
#include "SpriteSheet.h"
#include "white_home.h"
#include "sprite_growth_blue.h"
#include "sprite_growth_grey.h"

extern bool previewWhitePet;

// Which art the pet is currently drawn with. The pet home and the Status
// portrait both read it, so a stage-up (or any future outfit) changes both at
// once instead of each screen keeping its own copy of the mapping.
struct PetLook {
  const SpriteAsset *asset;
  uint16_t sheetW;
  uint16_t sheetH;
  const SpriteSheetRegion *regions;
  const uint8_t *eyeBase;
  const uint8_t *eyeOffsetX;
  const uint8_t *eyeOffsetY;
  uint8_t bodyRegionCount;
  // The white baby's face is animated by its own sequences rather than
  // following happiness.
  bool moodFace;
};

inline PetLook currentPetLook() {
  switch (previewWhitePet ? int(PET_STAGE_BABY) : PetTotoroState::stage()) {
    case PET_STAGE_ADULT:
      return {&sprite_growth_grey, SPRITE_GROWTH_GREY_SHEET_WIDTH, SPRITE_GROWTH_GREY_SHEET_HEIGHT,
              sprite_growth_greyRegions, sprite_growth_greyEyeBase, sprite_growth_greyEyeOffsetX,
              sprite_growth_greyEyeOffsetY, SPRITE_GROWTH_GREY_BODY_REGION_COUNT, true};
    case PET_STAGE_YOUTH:
      return {&sprite_growth_blue, SPRITE_GROWTH_BLUE_SHEET_WIDTH, SPRITE_GROWTH_BLUE_SHEET_HEIGHT,
              sprite_growth_blueRegions, sprite_growth_blueEyeBase, sprite_growth_blueEyeOffsetX,
              sprite_growth_blueEyeOffsetY, SPRITE_GROWTH_BLUE_BODY_REGION_COUNT, true};
    default:
      return {&white_home, WHITE_HOME_SHEET_WIDTH, WHITE_HOME_SHEET_HEIGHT, white_homeRegions,
              white_homeEyeBase, white_homeEyeOffsetX, white_homeEyeOffsetY,
              WHITE_HOME_BODY_REGION_COUNT, false};
  }
}

// Happiness picks the expression on the mood-driven sheets. Bands are
// lower-inclusive, and the returned index counts the strips left to right in
// the pose worksheets.
inline uint8_t petEyeVariantForHappiness(int happiness) {
  if (happiness >= 80) return 1;  // eye 2: happiest
  if (happiness >= 60) return 4;  // eye 5: excited
  if (happiness >= 40) return 2;  // eye 3: content
  if (happiness >= 20) return 0;  // eye 1: normal
  return 3;                       // eye 4: sad
}

#endif
