#ifndef _SCENE_STATUS_H_
#define _SCENE_STATUS_H_

#include <Arduino.h>
#include "GameScene.h"
#include "GameSceneIds.h"
#include "Input.h"
#include "TouchInput.h"
#include "PetTotoroState.h"
#include "GameProgress.h"
#include "PetLook.h"

// Read-only status screen reached from the pet's radial menu ("Info"). Laid out
// like a handheld pet's profile page: a portrait card (Totoro wearing its current
// face, its name, a mood badge and the coin purse) over an icon-led meter panel -
// heart bar for happiness, rice-ball stars for fullness, droplet stars for
// cleanness. No numbers or labels on the meters; the icons carry the meaning.
// Growth stage and care-XP are deliberately not shown - the pet grows from baby
// to adult on its own and the numbers behind that are not something the player
// acts on (the portrait shows whatever PetLook the home screen draws, so it
// follows stage-ups). It is a static screen drawn in initScene(), redrawn only
// if the pet's look or mood changes while it is open; render() is a no-op
// (per the project's static-screen guidance). Home or the Back button returns to
// the pet's home.
class Scene_Status : public GameScene {
  public:
    Scene_Status(TFT_eSPI *tft) {
      GameScene::_tft = tft;
    }

    void update(boolean isTouching, boolean *needChangeScene, int *nextSceneIndex) {
      const GameInput &input = Input::current();

      if (input.homePressed) {
        *needChangeScene = true;
        *nextSceneIndex = SCENE_PET_TOTORO;
        return;
      }

      if (isTouching && !wasTouching && millis() > suppressTouchUntilMs) {
        uint16_t touchX = 0;
        uint16_t touchY = 0;
        if (getTouchPoint(_tft, &touchX, &touchY)) {
          if (inRect(touchX, touchY, BACK_X, BACK_Y, BACK_W, BACK_H)) {
            addSound(NOTE_G5, noteDurationMs(8, 800));
            *needChangeScene = true;
            *nextSceneIndex = SCENE_PET_TOTORO;
          }
        }
      }

      wasTouching = isTouching;

      // Stats keep ticking while this screen is open (PetSim runs everywhere),
      // so the face and badge can go stale.
      if (portraitKey() != shownPortraitKey) {
        draw();
      }
    }

    void render() {
      // Static screen: nothing to animate.
    }

    void initScene() {
      wasTouching = false;
      suppressTouchUntilMs = millis() + 250;
      draw();
    }

    void destroyScene() {
      wasTouching = false;
      GameScene::destroyScene();
    }

  private:
    static const int16_t BACK_X = 60;
    static const int16_t BACK_Y = 276;
    static const int16_t BACK_W = 120;
    static const int16_t BACK_H = 34;

    static const int16_t CARD_X = 8;
    static const int16_t CARD_Y = 10;
    static const int16_t CARD_W = 224;
    static const int16_t CARD_H = 136;

    // The adult stand cell is 92x112, so this frame fits it with a 2px margin;
    // the shorter baby cell sits on the same floor.
    static const int16_t PORTRAIT_X = 16;
    static const int16_t PORTRAIT_Y = 18;
    static const int16_t PORTRAIT_W = 100;
    static const int16_t PORTRAIT_H = 120;
    static const int16_t PORTRAIT_GROUND_Y = PORTRAIT_Y + PORTRAIT_H - 22;

    static const int16_t INFO_CX = 174;
    static const int16_t BADGE_W = 100;
    static const int16_t BADGE_H = 24;
    static const int16_t BADGE_Y = 58;

    static const int16_t METER_X = 8;
    static const int16_t METER_Y = 156;
    static const int16_t METER_W = 224;
    static const int16_t METER_H = 108;
    static const int16_t METER_ROW_H = 34;
    static const int16_t ICON_CX = 32;
    static const int16_t GAUGE_X = 56;
    static const int16_t GAUGE_W = 164;

    static const int16_t STAR_R = 12;

    // Mood bands match petEyeVariantForHappiness() in PetLook.h, so the badge
    // and the face in the portrait always agree.
    static const uint8_t MOOD_COUNT = 5;

    boolean wasTouching = false;
    unsigned long suppressTouchUntilMs = 0;

    uint16_t bg() { return rgb565(168, 150, 224); }
    uint16_t bgDot() { return rgb565(186, 172, 236); }
    uint16_t panel() { return rgb565(244, 240, 252); }
    uint16_t panelEdge() { return rgb565(112, 92, 180); }
    uint16_t ink() { return rgb565(62, 52, 104); }
    uint16_t gaugeEmpty() { return rgb565(214, 208, 232); }
    uint16_t gaugeFill() { return rgb565(238, 196, 58); }
    uint16_t gaugeEdge() { return rgb565(96, 84, 140); }

    static bool inRect(uint16_t tx, uint16_t ty, int16_t x, int16_t y, int16_t w, int16_t h) {
      return (tx >= x && tx < x + w && ty >= y && ty < y + h);
    }

    static uint8_t moodBand(int happiness) {
      if (happiness >= 80) return 4;
      if (happiness >= 60) return 3;
      if (happiness >= 40) return 2;
      if (happiness >= 20) return 1;
      return 0;
    }

    uint32_t shownPortraitKey = 0;

    // Everything the portrait and badge depend on, packed so update() can spot
    // a change cheaply.
    uint32_t portraitKey() {
      PetLook look = currentPetLook();
      return ((uint32_t)(uintptr_t)look.asset << 8) ^
             ((uint32_t)moodBand(PetTotoroState::stats().happiness) << 1) ^
             (PetTotoroState::isSick() ? 1u : 0u);
    }

    void draw() {
      shownPortraitKey = portraitKey();
      drawBackground();

      drawPanel(CARD_X, CARD_Y, CARD_W, CARD_H);
      drawPortrait();

      const PetTotoroStats &s = PetTotoroState::stats();
      _tft->setTextDatum(TC_DATUM);
      _tft->setTextColor(ink(), panel());
      _tft->drawString("Totoro", INFO_CX, 26, 4);
      drawMoodBadge(s.happiness);
      drawCoins(INFO_CX, 110);

      drawPanel(METER_X, METER_Y, METER_W, METER_H);
      int16_t rowCy = METER_Y + 20;
      drawHeartIcon(ICON_CX, rowCy);
      drawBar(GAUGE_X, rowCy - 8, GAUGE_W, 16, s.happiness);

      rowCy += METER_ROW_H;
      drawRiceBallIcon(ICON_CX, rowCy);
      drawStarRow(rowCy, s.hunger);

      rowCy += METER_ROW_H;
      drawDropletIcon(ICON_CX, rowCy);
      drawStarRow(rowCy, s.cleanness);

      drawBackButton();
      _tft->setTextDatum(TL_DATUM);
    }

    void drawBackground() {
      _tft->fillScreen(bg());
      uint16_t dot = bgDot();
      for (int16_t y = 4; y < SCREENHEIGHT; y += 12) {
        int16_t shift = ((y / 12) & 1) ? 6 : 0;
        for (int16_t x = 4 + shift; x < SCREENWIDTH; x += 12) {
          _tft->fillRect(x, y, 2, 2, dot);
        }
      }
    }

    void drawPanel(int16_t x, int16_t y, int16_t w, int16_t h) {
      _tft->fillRoundRect(x + 2, y + 3, w, h, 10, rgb565(132, 114, 196));
      _tft->fillRoundRect(x, y, w, h, 10, panel());
      _tft->drawRoundRect(x, y, w, h, 10, panelEdge());
      _tft->drawRoundRect(x + 1, y + 1, w - 2, h - 2, 9, panelEdge());
    }

    // Composites the stand pose and the face for the current mood straight
    // from PROGMEM, one row at a time, over the frame's fill.
    void drawPortrait() {
      uint16_t frameFill = rgb565(214, 228, 246);
      uint16_t ground = rgb565(186, 214, 170);
      _tft->fillRoundRect(PORTRAIT_X, PORTRAIT_Y, PORTRAIT_W, PORTRAIT_H, 8, frameFill);
      _tft->fillRect(PORTRAIT_X + 2, PORTRAIT_GROUND_Y, PORTRAIT_W - 4,
                     PORTRAIT_Y + PORTRAIT_H - 4 - PORTRAIT_GROUND_Y, ground);
      _tft->drawRoundRect(PORTRAIT_X, PORTRAIT_Y, PORTRAIT_W, PORTRAIT_H, 8, panelEdge());

      PetLook look = currentPetLook();
      const SpriteAsset *asset = look.asset;
      const uint8_t standRgn = 3;  // TOTORO_RGN_STAND in Scene_PetTotoro.h
      SpriteSheetRegion body = SpriteSheet::readRegion(look.regions, standRgn);
      uint8_t variant =
          look.moodFace ? petEyeVariantForHappiness(PetTotoroState::stats().happiness) : 0;
      SpriteSheetRegion eye = SpriteSheet::readRegion(
          look.regions, pgm_read_byte(&look.eyeBase[standRgn]) + variant);
      int16_t eyeX = pgm_read_byte(&look.eyeOffsetX[standRgn]);
      int16_t eyeY = pgm_read_byte(&look.eyeOffsetY[standRgn]);

      // Small sheets (the white baby is 40x54) are blown up by whole pixels to
      // fill the frame, which keeps the pixel art crisp.
      const int16_t fitW = PORTRAIT_W - 4;
      const int16_t fitH = PORTRAIT_H - 4;
      uint8_t scale = 1;
      while ((int16_t)body.width * (scale + 1) <= fitW &&
             (int16_t)body.height * (scale + 1) <= fitH) {
        scale++;
      }
      int16_t w = (int16_t)body.width * scale;
      int16_t h = (int16_t)body.height * scale;
      if (w > SCREENWIDTH) return;
      int16_t ox = PORTRAIT_X + (PORTRAIT_W - w) / 2;
      int16_t oy = PORTRAIT_Y + PORTRAIT_H - 4 - h;

      uint16_t *line = renderbuf[0];
      for (int16_t r = 0; r < h; r++) {
        int16_t dy = oy + r;
        int16_t sr = r / scale;
        uint16_t rowBg = dy >= PORTRAIT_GROUND_Y ? ground : frameFill;
        for (int16_t c = 0; c < w; c++) {
          int16_t sc = c / scale;
          line[c] = rowBg;
          if (spriteAssetMaskBit(asset, body.x + sc, body.y + sr)) {
            line[c] = spriteAssetPixelRgb565(asset, body.x + sc, body.y + sr);
          }
          int16_t ex = sc - eyeX;
          int16_t ey = sr - eyeY;
          if (ex >= 0 && ey >= 0 && ex < (int16_t)eye.width && ey < (int16_t)eye.height &&
              spriteAssetMaskBit(asset, eye.x + ex, eye.y + ey)) {
            line[c] = spriteAssetPixelRgb565(asset, eye.x + ex, eye.y + ey);
          }
        }
        _tft->pushImage(ox, dy, w, 1, line);
      }
    }

    // Badge colours climb like a friendship rank; the star count rises with it.
    void drawMoodBadge(int happiness) {
      static const char *const labels[MOOD_COUNT] = {"Gloomy", "Okay", "Content", "Happy",
                                                     "Overjoyed"};
      static const uint8_t stars[MOOD_COUNT] = {0, 1, 1, 2, 2};
      static const uint8_t fills[MOOD_COUNT][3] = {
          {214, 214, 226}, {126, 176, 242}, {244, 150, 196}, {128, 204, 112}, {248, 196, 64}};
      static const uint8_t edges[MOOD_COUNT][3] = {
          {130, 130, 150}, {58, 110, 190}, {196, 84, 140}, {64, 146, 58}, {196, 132, 20}};

      uint8_t band = moodBand(happiness);
      const char *label = labels[band];
      uint8_t starCount = stars[band];
      uint16_t fill = rgb565(fills[band][0], fills[band][1], fills[band][2]);
      uint16_t edge = rgb565(edges[band][0], edges[band][1], edges[band][2]);
      if (PetTotoroState::isSick()) {
        label = "Needs love";
        starCount = 0;
        fill = rgb565(244, 132, 132);
        edge = rgb565(178, 52, 52);
      }

      int16_t x = INFO_CX - BADGE_W / 2;
      _tft->fillRoundRect(x, BADGE_Y, BADGE_W, BADGE_H, BADGE_H / 2, fill);
      _tft->drawRoundRect(x, BADGE_Y, BADGE_W, BADGE_H, BADGE_H / 2, edge);
      _tft->drawRoundRect(x + 1, BADGE_Y + 1, BADGE_W - 2, BADGE_H - 2, BADGE_H / 2 - 1,
                          TFT_WHITE);

      const int16_t starGap = 12;
      int16_t textW = _tft->textWidth(label, 2);
      int16_t contentW = textW + starCount * starGap + (starCount ? 2 : 0);
      int16_t sx = INFO_CX - contentW / 2;
      int16_t cy = BADGE_Y + BADGE_H / 2;
      for (uint8_t i = 0; i < starCount; i++) {
        drawStar(sx + 5 + i * starGap, cy, 6, 2, TFT_WHITE, rgb565(255, 236, 120), edge, fill);
      }
      _tft->setTextDatum(ML_DATUM);
      _tft->setTextColor(ink(), fill);
      _tft->drawString(label, sx + contentW - textW, cy + 1, 2);
    }

    void drawCoins(int16_t cx, int16_t cy) {
      char buf[12];
      snprintf(buf, sizeof(buf), "%d", GameProgress::getCoins());
      int16_t textW = _tft->textWidth(buf, 4);
      const int16_t iconR = 10;
      int16_t contentW = iconR * 2 + 6 + textW;
      int16_t x = cx - contentW / 2;
      drawCoinIcon(x + iconR, cy, iconR);
      _tft->setTextDatum(ML_DATUM);
      _tft->setTextColor(ink(), panel());
      _tft->drawString(buf, x + iconR * 2 + 6, cy + 1, 4);
    }

    void drawBar(int16_t x, int16_t y, int16_t w, int16_t h, int value) {
      if (value < 0) value = 0;
      if (value > PET_STAT_MAX) value = PET_STAT_MAX;
      int16_t r = h / 2;
      _tft->fillRoundRect(x, y, w, h, r, gaugeEmpty());
      int16_t fillW = (int32_t)(w - 4) * value / PET_STAT_MAX;
      if (fillW > 0) {
        int16_t fr = r - 2;
        if (fillW < fr * 2) fr = fillW / 2;
        _tft->fillRoundRect(x + 2, y + 2, fillW, h - 4, fr, gaugeFill());
        if (fillW > 6) {
          _tft->drawFastHLine(x + 2 + fr, y + 3, fillW - fr * 2, rgb565(252, 232, 150));
        }
      }
      _tft->drawRoundRect(x, y, w, h, r, gaugeEdge());
    }

    // One star per pip, filled in half-star steps so a stat between pips
    // still moves the meter.
    void drawStarRow(int16_t cy, int value) {
      if (value < 0) value = 0;
      int halves = value * PET_STAT_PIPS * 2 / PET_STAT_MAX;
      int16_t cx = GAUGE_X + STAR_R + 1;
      int16_t pitch = (GAUGE_W - 2 * STAR_R - 2) / (PET_STAT_PIPS - 1);
      for (int i = 0; i < PET_STAT_PIPS; i++) {
        int filled = halves - i * 2;
        uint8_t fillHalves = filled >= 2 ? 2 : (filled == 1 ? 1 : 0);
        drawStar(cx + i * pitch, cy, STAR_R, fillHalves, gaugeEmpty(), gaugeFill(),
                 gaugeEdge(), panel());
      }
    }

    // Even-odd test against a point-up, 10-vertex star of radius r.
    static bool insideStar(float px, float py, float r) {
      static float ux[10];
      static float uy[10];
      static bool ready = false;
      if (!ready) {
        for (int i = 0; i < 10; i++) {
          float a = -PI / 2 + i * PI / 5;
          float rr = (i & 1) ? 0.46f : 1.0f;
          ux[i] = cos(a) * rr;
          uy[i] = sin(a) * rr;
        }
        ready = true;
      }
      px /= r;
      py /= r;
      bool in = false;
      for (int i = 0, j = 9; i < 10; j = i++) {
        if (((uy[i] > py) != (uy[j] > py)) &&
            (px < (ux[j] - ux[i]) * (py - uy[i]) / (uy[j] - uy[i]) + ux[i])) {
          in = !in;
        }
      }
      return in;
    }

    // Rasterised per pixel so a half-filled star is a clean vertical split.
    // fillHalves: 0 empty, 1 left half, 2 full. back is the colour behind it.
    void drawStar(int16_t cx, int16_t cy, int16_t r, uint8_t fillHalves, uint16_t empty,
                  uint16_t fill, uint16_t edge, uint16_t back) {
      static uint16_t line[32];
      int16_t size = r * 2 + 1;
      if (size > 32) return;
      int16_t x0 = cx - r;
      for (int16_t y = 0; y < size; y++) {
        float py = y - r + 0.5f;
        for (int16_t x = 0; x < size; x++) {
          float px = x - r;
          line[x] = back;
          if (!insideStar(px, py, r + 0.6f)) continue;
          if (!insideStar(px * 1.22f, py * 1.22f + 0.4f, r + 0.6f)) {
            line[x] = edge;
          } else if (fillHalves == 2 || (fillHalves == 1 && x < r)) {
            line[x] = fill;
          } else {
            line[x] = empty;
          }
        }
        _tft->pushImage(x0, cy - r + y, size, 1, line);
      }
    }

    void drawHeartIcon(int16_t cx, int16_t cy) {
      uint16_t edge = rgb565(150, 30, 70);
      uint16_t fill = rgb565(240, 84, 128);
      _tft->fillCircle(cx - 5, cy - 3, 7, edge);
      _tft->fillCircle(cx + 5, cy - 3, 7, edge);
      _tft->fillTriangle(cx - 12, cy - 1, cx + 12, cy - 1, cx, cy + 12, edge);
      _tft->fillCircle(cx - 5, cy - 3, 5, fill);
      _tft->fillCircle(cx + 5, cy - 3, 5, fill);
      _tft->fillTriangle(cx - 10, cy - 2, cx + 10, cy - 2, cx, cy + 9, fill);
      _tft->fillCircle(cx - 6, cy - 5, 2, rgb565(252, 190, 206));
    }

    // Triangle grown by r on every side, which rounds its corners.
    void fillRoundTriangle(int16_t ax, int16_t ay, int16_t bx, int16_t by, int16_t cx, int16_t cy,
                           int16_t r, uint16_t color) {
      const int16_t px[3] = {ax, bx, cx};
      const int16_t py[3] = {ay, by, cy};
      float mx = (ax + bx + cx) / 3.0f;
      float my = (ay + by + cy) / 3.0f;
      _tft->fillTriangle(ax, ay, bx, by, cx, cy, color);
      for (int i = 0; i < 3; i++) {
        int j = (i + 1) % 3;
        _tft->fillCircle(px[i], py[i], r, color);
        float ex = px[j] - px[i];
        float ey = py[j] - py[i];
        float len = sqrt(ex * ex + ey * ey);
        float nx = ey / len * r;
        float ny = -ex / len * r;
        if ((px[i] + nx - mx) * nx + (py[i] + ny - my) * ny < 0) {
          nx = -nx;
          ny = -ny;
        }
        int16_t ox = (int16_t)round(nx);
        int16_t oy = (int16_t)round(ny);
        _tft->fillTriangle(px[i], py[i], px[j], py[j], px[j] + ox, py[j] + oy, color);
        _tft->fillTriangle(px[i], py[i], px[i] + ox, py[i] + oy, px[j] + ox, py[j] + oy, color);
      }
    }

    void drawRiceBallIcon(int16_t cx, int16_t cy) {
      fillRoundTriangle(cx, cy - 9, cx - 10, cy + 7, cx + 10, cy + 7, 4, rgb565(70, 70, 90));
      fillRoundTriangle(cx, cy - 9, cx - 10, cy + 7, cx + 10, cy + 7, 2, TFT_WHITE);
      _tft->fillRect(cx - 5, cy + 3, 11, 7, rgb565(36, 58, 44));
    }

    void drawDropletIcon(int16_t cx, int16_t cy) {
      uint16_t edge = rgb565(30, 80, 150);
      uint16_t fill = rgb565(96, 170, 240);
      _tft->fillCircle(cx, cy + 4, 9, edge);
      _tft->fillTriangle(cx, cy - 14, cx - 9, cy + 3, cx + 9, cy + 3, edge);
      _tft->fillCircle(cx, cy + 4, 7, fill);
      _tft->fillTriangle(cx, cy - 11, cx - 7, cy + 3, cx + 7, cy + 3, fill);
      _tft->fillCircle(cx - 3, cy + 3, 2, rgb565(214, 236, 255));
    }

    void drawCoinIcon(int16_t cx, int16_t cy, int16_t r) {
      _tft->fillCircle(cx, cy, r, rgb565(176, 120, 20));
      _tft->fillCircle(cx, cy, r - 2, rgb565(248, 200, 60));
      _tft->drawCircle(cx, cy, r - 5, rgb565(200, 140, 30));
      _tft->fillCircle(cx - 3, cy - 3, 2, rgb565(255, 240, 170));
    }

    void drawBackButton() {
      uint16_t c = rgb565(112, 92, 180);
      _tft->fillRoundRect(BACK_X + 2, BACK_Y + 3, BACK_W, BACK_H, BACK_H / 2, rgb565(132, 114, 196));
      _tft->fillRoundRect(BACK_X, BACK_Y, BACK_W, BACK_H, BACK_H / 2, c);
      _tft->drawRoundRect(BACK_X, BACK_Y, BACK_W, BACK_H, BACK_H / 2, rgb565(236, 230, 252));
      _tft->setTextDatum(MC_DATUM);
      _tft->setTextColor(TFT_WHITE, c);
      _tft->drawString("Back", SCREENWIDTH / 2, BACK_Y + BACK_H / 2 + 1, 2);
      _tft->setTextDatum(TL_DATUM);
    }
};

#endif
