#ifndef _SCENE_CATBUSCROSS_H_
#define _SCENE_CATBUSCROSS_H_

#include <Arduino.h>
#include "GameScene.h"
#include "GameSceneIds.h"
#include "GameResult.h"
#include "Input.h"
#include "ml/MLGameHooks.h"
#include "SpriteSheet.h"
#include "SpriteText.h"
#include "TouchInput.h"
#include "image_catbus_cross_bg.h"
#include "sprite_catbus_soot.h"
#include "sprite_digits.h"
#include "sprite_mei.h"

#include "CrossingLayout.h"
#include "sprite_crossing_bus.h"
#include "sprite_crossing_flood.h"
#include "sprite_crossing_express.h"
#include "sprite_crossing_leaf.h"
#include "sprite_crossing_door.h"
#include "sprite_crossing_walls.h"
#include "sprite_acorn.h"

// Left/right steer; Home or a fresh upper-screen tap hops through a gate.
// The lower half also steers for players using only the touchscreen.
#define CBC_MEI_W 24
#define CBC_MEI_H 34

#define CBC_FIELD_X0 10
#define CBC_FIELD_X1 (SCREENWIDTH - 11)
#define CBC_GOAL_ROW (CBC_LANE_COUNT + 1)
#define CBC_PLAYER_SPEED 4.0f
#define CBC_MEI_FRAME_MS 90
#define CBC_HOP_COOLDOWN_MS 200
#define CBC_INTRO_GRACE_MS 350
#define CBC_HIT_HOLD_MS 700
#define CBC_START_ATTEMPTS 3
enum CrossingMode { CBC_EASY, CBC_HARD, CBC_EXPERT };
struct CrossingRules {
  float speed;
  unsigned long floodDelay, floodStep;
  int multiplier;
};
static const CrossingRules CBC_RULES[] = {
  {1.0f, 0, 0, 1}, {1.25f, 10000, 1000, 2}, {1.35f, 8000, 800, 3}
};
static_assert(SPRITE_CROSSING_FLOOD_HEIGHT == CBC_ROW_STEP, "Flood must match road pitch");
// Collision inset: a graze that only clips the outline should not count.
#define CBC_HIT_INSET 3

#define CBC_BANNER_POOL 8
#define CBC_BANNER_Y 150
// "Tap for difficulty" pill, sat just under the banner glyphs (which are 20px tall).
#define CBC_HINT_Y 174
#define CBC_HINT_H 22

enum CatBusCrossState {
  CBC_STATE_SELECT,
  CBC_STATE_READY,
  CBC_STATE_PLAYING,
  CBC_STATE_HIT,
  CBC_STATE_BOARDING,
  CBC_STATE_WON,
  CBC_STATE_LOST
};

class Scene_CatBusCross : public GameScene {
  public:
    Scene_CatBusCross(TFT_eSPI *tft) {
      GameScene::_tft = tft;
    }

    void update(boolean isTouching, boolean *needChangeScene, int *nextSceneIndex) {
      const GameInput &input = Input::current();
      unsigned long now = millis();

      if (state == CBC_STATE_SELECT) {
        if (now > suppressInputUntilMs) {
          if (input.leftPressed || input.rightPressed) {
            mode = (mode + (input.rightPressed ? 1 : 2)) % 3;
            drawChoices();
          }
          if (input.homePressed) {
            resetRound(now);
          } else if (isTouching && !wasTouching) {
            uint16_t x, y;
            if (getTouchPoint(_tft, &x, &y) && x >= 18 && x < 222 && y >= 61) {
              int choice = (y - 61) / 66;
              if (choice < 3 && (y - 61) % 66 < 58) {
                mode = choice;
                resetRound(now);
              }
            }
          }
        }
        wasTouching = isTouching;
        return;
      }

      if (state == CBC_STATE_BOARDING) {
        boardBus(now);
        wasTouching = isTouching;
        return;
      }

      if (state == CBC_STATE_WON || state == CBC_STATE_LOST) {
        // Home ends the visit and collects the payout; a tap returns to mode selection.
        if (input.homePressed) {
          *needChangeScene = true;
          *nextSceneIndex = gameExitSceneIndex();
        } else if (isTouching && !wasTouching) {
          showChoices(now);
        }
        wasTouching = isTouching;
        return;
      }

      if (state == CBC_STATE_READY) {
        if (now > suppressInputUntilMs && (input.homePressed || (isTouching && !wasTouching))) {
          beginPlay(now);
        }
        wasTouching = isTouching;
        return;
      }

      // Freeze the flood on impact so the player sees what caught Mei.
      if (state != CBC_STATE_HIT || flooded == 0) updateTraffic();

      if (state == CBC_STATE_HIT) {
        if (now >= hitUntilMs) {
          clearFlood();
          if (mode != CBC_EASY) layoutTraffic();
          placePickups();
          startAttempt(now);
          hideBanner();
        }
        wasTouching = isTouching;
        return;
      }

      if (mode != CBC_EASY && advanceFlood(now)) {
        onHit(now);
        wasTouching = isTouching;
        return;
      }
      updatePlayer(input, isTouching, now);
      if (playerRow >= CBC_GOAL_ROW) {
        state = CBC_STATE_BOARDING;
        boardingMs = now;
        leaf->setPos(0, SCREENHEIGHT);
      } else if (playerRow > 0) {
        bool contact = hitsTraffic(playerRow - 1);
        if (!contact) protectedRow = -1;
        if (contact && protectedRow != playerRow) {
          if (shield) {
            shield = false;
            protectedRow = playerRow;
            leaf->setPos(0, SCREENHEIGHT);
            addSound(NOTE_E5, noteDurationMs(16, 900));
          } else {
            onHit(now);
          }
        }
        if (state == CBC_STATE_PLAYING) collectPickups();
      }
      wasTouching = isTouching;
    }

    void render() {
      if (state != CBC_STATE_SELECT) renderScene();
    }

    void initScene() {
      setBackgroundAsset(&catbus_cross_bg);

      for (Avatar *&wall : walls) wall = makeSprite(sprite_crossing_walls, 9);
      for (Avatar *&item : acorns) item = makeSprite(sprite_acorn);
      // The growing edge is behind Mei and traffic until the row is lost.
      edgeArt.mask = edgeMask;
      edge = makeSprite(edgeArt);
      for (Avatar *&eye : warnings) eye = makeSprite(sprite_catbus_soot);
      player = meiSheet().createAvatar(0, 0, meiRunRegion(0));
      appendAvatar(player);

      leaf = makeSprite(sprite_crossing_leaf);
      for (int lane = 0; lane < CBC_LANE_COUNT; ++lane) {
        const SpriteAsset *asset = isBus(lane) ? &sprite_crossing_bus : &sprite_catbus_soot;
        SpriteSheet sheet(asset);
        for (int j = 0; j < capacity(lane); ++j) {
          Avatar *a = sheet.createAvatar(0, 0, SpriteBitmapRegion{0, 0, asset->sheetWidth, asset->sheetHeight});
          a->setFlipX(CBC_SPEED[lane] < 0);
          traffic[lane][j] = a;
          appendAvatar(a);
        }
      }

      arrival = makeSprite(sprite_crossing_bus);
      door = makeSprite(sprite_crossing_door);
      SpriteSheet floodSheet(&sprite_crossing_flood);
      for (Avatar *&band : floodBands) {
        band = floodSheet.createAvatar(0, SCREENHEIGHT, 0, 0, SCREENWIDTH, CBC_ROW_STEP);
        appendAvatar(band);
      }

      SpriteSheet digits = digitSheet();
      SpriteSheetRegion zero = SpriteSheet::readRegion(sprite_digitsRegions, 0);
      for (int i = 0; i < 2; i++) {
        scoreDigits[i] = digits.createAvatar(
            i == 0 ? 36 : 218, 10, zero);
        appendAvatar(scoreDigits[i]);
      }

      SpriteSheet letters = SpriteText::letterSheet();
      SpriteSheetRegion placeholder = SpriteSheet::readRegion(sprite_lettersRegions, 0);
      for (int i = 0; i < CBC_BANNER_POOL; i++) {
        bannerGlyphs[i] = letters.createAvatar(-100, -100, placeholder);
        appendAvatar(bannerGlyphs[i]);
      }

      wasTouching = false;
      mode = CBC_EASY;
      showChoices(millis());
    }

    void destroyScene() {
      player = NULL;
      for (int i = 0; i < CBC_LANE_COUNT; i++) {
        for (Avatar *&a : traffic[i]) a = nullptr;
      }
      for (int i = 0; i < 2; i++) {
        scoreDigits[i] = NULL;
      }
      for (int i = 0; i < CBC_BANNER_POOL; i++) {
        bannerGlyphs[i] = NULL;
      }
      wasTouching = false;
      GameScene::destroyScene();
    }

  private:
    Avatar *player = NULL;
    Avatar *traffic[CBC_LANE_COUNT][3] = {};
    Avatar *scoreDigits[2];
    Avatar *bannerGlyphs[CBC_BANNER_POOL];

    CatBusCrossState state = CBC_STATE_SELECT;
    int mode = CBC_EASY;
    int pattern[4] = {};
    Avatar *walls[4], *acorns[3], *leaf, *arrival, *door, *warnings[3];
    bool collected[3] = {}, shield = false, leafTaken = false;
    int protectedRow = -1;
    unsigned long boardingMs = 0;

    Avatar *makeSprite(const SpriteAsset &asset, int height = 0) {
      Avatar *a = SpriteSheet(&asset).createAvatar(0, SCREENHEIGHT, 0, 0,
          asset.sheetWidth, height ? height : asset.sheetHeight);
      appendAvatar(a);
      return a;
    }
    Avatar *floodBands[CBC_GOAL_ROW] = {};
    // Only the leading row needs a writable 1-bit mask. Settled rows share flash art.
    uint8_t edgeMask[(SCREENWIDTH / 8) * CBC_ROW_STEP];
    SpriteAsset edgeArt = sprite_crossing_flood;
    Avatar *edge = nullptr;
    static constexpr int spawnCount = 12;
    static int spawnX(int index) {
      static const uint8_t order[spawnCount] = {1, 9, 5, 2, 8, 6, 0, 10, 4, 3, 11, 7};
      return order[index] * pitch + pitch / 2;
    }
    static constexpr int pitch = SCREENWIDTH / spawnCount;
    int settled = 0;
    int flooded = 0;
    unsigned long attemptStartMs = 0;
    int warningSeconds = 4;
    int playerRow = 0;
    int attemptsLeft = CBC_START_ATTEMPTS;
    int dodged = 0;
    int meiFrame = 0;
    unsigned long meiFrameMs = 0;
    unsigned long lastHopMs = 0;
    unsigned long suppressInputUntilMs = 0;
    unsigned long hitUntilMs = 0;
    unsigned long roundStartMs = 0;
    boolean wasTouching = false;

    SpriteSheet meiSheet() const {
      return SpriteSheet(sprite_mei, sprite_meiMask, SPRITE_MEI_WIDTH, SPRITE_MEI_HEIGHT);
    }

    SpriteSheet digitSheet() const {
      return SpriteSheet(sprite_digits, sprite_digitsMask, SPRITE_DIGITS_WIDTH, SPRITE_DIGITS_HEIGHT);
    }

    SpriteSheetRegion meiRunRegion(int frame) const {
      return SpriteSheet::readRegion(sprite_meiRegions, frame % 6);
    }

    static bool isBus(int lane) { return lane == 1 || lane == 3; }
    static int capacity(int lane) { return lane == 0 || lane == 4 ? 3 : 2; }
    int trafficCount(int lane) const {
      if (mode == CBC_EXPERT) return capacity(lane);
      return isBus(lane) && mode == CBC_EASY ? 1 : 2;
    }

    static int rowBottom(int row) { return CBC_START_BOTTOM - row * CBC_ROW_STEP; }
    static int playerY(int row) { return rowBottom(row) - CBC_MEI_H + 1; }

    bool canHop() const {
      if (playerRow >= CBC_GOAL_ROW) return false;
      const float center = player->x + CBC_MEI_W / 2;
      const int tolerance = CBC_GAP_HALF - CBC_MEI_W / 2 + CBC_HIT_INSET;
      const auto &gates = mode == CBC_EXPERT && playerRow > 0 && playerRow < CBC_LANE_COUNT
                        ? CBC_VARIANTS[pattern[playerRow - 1]] : CBC_GAPS[playerRow];
      for (int gate : gates) {
        if (gate >= 0 && center >= gate - tolerance && center <= gate + tolerance) return true;
      }
      return false;
    }

    void layoutWalls() {
      // Alternate left and right families. Each wall can independently vary
      // its two openings, with at least 40 pixels between successive centers.
      int layout = mode == CBC_EXPERT ? random(0, 32) : 0;
      for (int i = 0; i < 4; ++i) {
        pattern[i] = ((layout ^ i) & 1) + 2 * ((layout >> (i+1)) & 1);
        Avatar *wall = walls[i];
        if (mode == CBC_EXPERT) {
          SpriteSheet(&sprite_crossing_walls).applyRegion(wall, 0, pattern[i]*9, SCREENWIDTH, 9);
          wall->setPos(0, rowBottom(i+2));
          wall->requestRedraw();
        } else wall->setPos(0, SCREENHEIGHT);
      }
    }

    void placePickups() {
      static const int centers[] = {68, 174, 60};
      for (int i = 0; i < 3; ++i) {
        bool active = mode != CBC_EASY && !collected[i] && (i < 2 || mode == CBC_EXPERT);
        acorns[i]->setPos(centers[i] - 7, active ? rowBottom(1 + i*2) - 24 : SCREENHEIGHT);
        acorns[i]->requestRedraw();
      }
      leaf->setPos(152, mode != CBC_EASY && !leafTaken ? rowBottom(2) - 21 : SCREENHEIGHT);
      leaf->requestRedraw();
    }

    void collectPickups() {
      if (mode == CBC_EASY) return;
      for (int i = 0; i < 3; ++i) {
        if (playerRow == 1 + 2*i && acorns[i]->y < SCREENHEIGHT &&
            fabsf(player->x + 12 - acorns[i]->x - 7) <= 13) {
          collected[i] = true;
          acorns[i]->setPos(0, SCREENHEIGHT);
          addSound(NOTE_G5, noteDurationMs(16, 900));
        }
      }
      if (playerRow == 2 && !leafTaken && fabsf(player->x + 12 - 160) <= 13) {
        leafTaken = shield = true;
        addSound(NOTE_E5, noteDurationMs(16, 900));
      }
      if (shield) leaf->setPos(player->x + 4, player->y - 5);
    }

    void layoutTraffic() {
      static const int firstX[CBC_LANE_COUNT] = {22, 156, 66, 26, 8};
      for (int lane = 0; lane < CBC_LANE_COUNT; ++lane) {
        for (int j = 0; j < trafficCount(lane); ++j) {
          Avatar *a = traffic[lane][j];
          if (isBus(lane)) {
            const auto &bus = mode == CBC_EXPERT ? sprite_crossing_express : sprite_crossing_bus;
            SpriteSheet(&bus).applyRegion(a, 0, 0, bus.sheetWidth, bus.sheetHeight);
          }
          int x = firstX[lane] + j * (SCREENWIDTH + a->width) / trafficCount(lane);
          if (x >= SCREENWIDTH) x -= SCREENWIDTH + a->width;
          a->setPos(x, rowBottom(lane + 1) - (32 + a->height) / 2);
          a->requestRedraw();
        }
        for (int j = trafficCount(lane); j < capacity(lane); ++j)
          traffic[lane][j]->setPos(0, SCREENHEIGHT);
      }
    }

    void updateTraffic() {
      // Band zero is the start strip, band one covers lane zero.
      for (int lane = flooded > 0 ? flooded - 1 : 0; lane < CBC_LANE_COUNT; ++lane) {
        for (int j = 0; j < trafficCount(lane); ++j) {
          Avatar *a = traffic[lane][j];
          a->x += CBC_SPEED[lane] * CBC_RULES[mode].speed;
          const int period = SCREENWIDTH + a->width;
          if (a->x >= SCREENWIDTH) a->x -= period;
          else if (a->x <= -(int)a->width) a->x += period;
        }
      }
      requestRender();
    }

    bool hitsTraffic(int lane) const {
      for (int j = 0; j < trafficCount(lane); ++j) {
        const Avatar *a = traffic[lane][j];
        if (player->x + CBC_HIT_INSET < a->x + a->width - CBC_HIT_INSET &&
            a->x + CBC_HIT_INSET < player->x + CBC_MEI_W - CBC_HIT_INSET) return true;
      }
      return false;
    }

    void placePlayer(int row) {
      playerRow = row;
      player->y = playerY(row);
      player->requestRedraw();
    }

    void resetPlayer() {
      player->setPos(SCREENWIDTH / 2 - CBC_MEI_W / 2, playerY(0));
      player->setVelocity(0, 0);
      player->setFlipX(false);
      playerRow = 0;
      lastHopMs = 0;
      meiFrame = 0;
      meiSheet().applyRegion(player, meiRunRegion(0));
      player->requestRedraw();
    }

    void updatePlayer(const GameInput &input, boolean isTouching, unsigned long now) {
      uint16_t tx = 0, ty = 0;
      bool touched = isTouching && now > suppressInputUntilMs && getTouchPoint(_tft, &tx, &ty);
      bool hop = input.homePressed || (touched && !wasTouching && ty < SCREENHEIGHT / 2);
      int direction = input.left ? -1 : (input.right ? 1 : 0);
      if (!direction && touched && ty >= SCREENHEIGHT / 2) {
        direction = tx < SCREENWIDTH / 2 ? -1 : 1;
      }
      // The start and finish each have one centered opening.
      float vx = playerRow == 0 ? 0 : direction * CBC_PLAYER_SPEED;
      player->x += vx;

      if (player->x < CBC_FIELD_X0) {
        player->x = CBC_FIELD_X0;
      } else if (player->x + CBC_MEI_W - 1 > CBC_FIELD_X1) {
        player->x = CBC_FIELD_X1 - CBC_MEI_W + 1;
      }

      if (vx != 0.0f) {
        player->setFlipX(vx < 0);
        if ((now - meiFrameMs) >= CBC_MEI_FRAME_MS) {
          meiFrame = (meiFrame + 1) % 6;
          meiFrameMs = now;
          meiSheet().applyRegion(player, meiRunRegion(meiFrame));
        }
        requestRender();
      }

      if (hop && now - lastHopMs >= CBC_HOP_COOLDOWN_MS) {
        lastHopMs = now;
        if (!canHop()) {
          addSound(NOTE_A3, noteDurationMs(32, 700));
          return;
        }
        placePlayer(playerRow + 1);
        if (playerRow <= CBC_LANE_COUNT) {
          dodged++;
        }
        drawScore();
        addSound(NOTE_G4, noteDurationMs(16, 900));
        requestRender();
      }
    }

    void drawScore() {
      SpriteSheet sheet = digitSheet();
      const int row = playerRow > CBC_LANE_COUNT ? CBC_LANE_COUNT : playerRow;
      for (int i = 0; i < 2; ++i) {
        const int digit = i == 0 ? row : attemptsLeft;
        sheet.applyRegion(scoreDigits[i], SpriteSheet::readRegion(sprite_digitsRegions, digit));
        scoreDigits[i]->requestRedraw();
      }
      requestRender();
    }

    void showBanner(const char *text) {
      SpriteSheet sheet = SpriteText::letterSheet();
      int width = SpriteText::measureWidth(text);
      int cursor = (SCREENWIDTH - width) / 2;
      int count = 0;

      for (const char *p = text; *p != '\0' && count < CBC_BANNER_POOL; ++p) {
        int index = SpriteText::letterRegionIndex(*p);
        if (index < 0) {
          cursor += SPRITE_LETTERS_CELL_W / 2;
          continue;
        }
        sheet.applyRegion(bannerGlyphs[count], SpriteSheet::readRegion(sprite_lettersRegions, index));
        bannerGlyphs[count]->setPos(cursor, CBC_BANNER_Y);
        bannerGlyphs[count]->requestRedraw();
        count++;
        cursor += SPRITE_LETTERS_CELL_W + 2;
      }

      for (int i = count; i < CBC_BANNER_POOL; i++) {
        bannerGlyphs[i]->setPos(-100, -100);
      }
      requestRender();
    }

    void hideBanner() {
      for (int i = 0; i < CBC_BANNER_POOL; i++) {
        bannerGlyphs[i]->setPos(-100, -100);
      }
      requestRender();
    }

    // ---- round flow --------------------------------------------------------

    void showChoices(unsigned long now) {
      state = CBC_STATE_SELECT;
      suppressInputUntilMs = now + CBC_INTRO_GRACE_MS;
      drawBackgroundAsset(&catbus_cross_bg);
      drawChoices();
    }

    void drawChoices() {
      const uint16_t pine = rgb565(28, 69, 65), cream = rgb565(255, 239, 180);
      const uint16_t gold = rgb565(255, 202, 99), ink = rgb565(51, 35, 54);
      _tft->setTextDatum(MC_DATUM);
      static const char *titles[] = {"EASY", "HARD", "EXPERT"};
      for (int i = 0; i < 3; ++i) {
        int y = 61 + i * 66;
        bool selected = mode == i;
        _tft->fillRoundRect(18, y, 204, 58, 6, ink);
        _tft->fillRoundRect(20, y+2, 200, 54, 5, selected ? gold : pine);
        _tft->setTextColor(selected ? ink : cream);
        _tft->setTextSize(2);
        _tft->drawString(titles[i], 120, y + 29, 1);
        _tft->setTextSize(1);
      }
      _tft->fillRoundRect(18, 267, 204, 35, 5, pine);
      _tft->setTextColor(cream);
      _tft->drawString("LEFT / RIGHT   HOME TO SELECT", 120, 284, 1);
      _tft->setTextDatum(TL_DATUM);
    }

    void hideEdge() {
      edge->setPos(0, SCREENHEIGHT);
      settled = 0;
      for (Avatar *eye : warnings) eye->setPos(0, SCREENHEIGHT);
    }

    void clearFlood() {
      for (Avatar *band : floodBands) band->setPos(0, SCREENHEIGHT);
      hideEdge();
      flooded = 0;
    }

    void startAttempt(unsigned long now) {
      state = CBC_STATE_PLAYING;
      attemptStartMs = now;
      warningSeconds = 4;
    }

    // Unmask one round puff at a time in the shared artwork.
    void uncoverPuff(int cx, int cy) {
      for (int dy = -15; dy <= 15; ++dy) {
        int y = cy + dy;
        if (y < 0 || y >= CBC_ROW_STEP) continue;
        for (int dx = -15; dx <= 15; ++dx) {
          int x = cx + dx;
          if (x < 0 || x >= SCREENWIDTH || dx * dx + dy * dy > 225) continue;
          int offset = y * (SCREENWIDTH / 8) + x / 8;
          edgeMask[offset] |= pgm_read_byte(sprite_crossing_flood.mask + offset) & (128 >> (x & 7));
        }
      }
      edge->requestRedraw();
    }

    // Sprites surface in three clusters, then spread sideways to fill the gaps.
    // Adjacent mounds overlap, keeping the rising edge uneven between arrivals.
    void growEdge(unsigned long phase, unsigned long step) {
      const int top = SCREENHEIGHT - (flooded + 1) * CBC_ROW_STEP;
      const bool mirror = (flooded & 1) != 0;
      // Two extra beats allow the last sprite to finish climbing.
      const int beat = phase * (spawnCount + 2) * 100 / step;
      if (!settled) {
        memset(edgeMask, 0, sizeof(edgeMask));
        edge->setFlipX(mirror);
        edge->setPos(0, top);
      }
      // Give new arrivals a head start before the lower layer piles up.
      while (settled < spawnCount + 2 && beat >= 50 + settled * 100) {
        if (settled < spawnCount) uncoverPuff(spawnX(settled), 31);
        if (settled >= 2) uncoverPuff(spawnX(settled - 2), 11);
        ++settled;
      }
      for (int i = 0; i < 3; ++i) {
        Avatar *eye = warnings[i];
        if (beat < i * 100) continue;
        // Keep the same avatar for the entire hop, then reuse it three beats later.
        int index = i + (beat / 100 - i) / 3 * 3;
        if (index >= spawnCount) {
          eye->setPos(0, SCREENHEIGHT);
          continue;
        }
        int age = beat - index * 100;
        int cx = spawnX(index);
        if (mirror) cx = SCREENWIDTH - cx;
        int rise = age < 150 ? age * 34 / 150 : 34 - (age - 150) / 6;
        if (!flooded && index < 3 && age < 150) rise += (150 - age) / 10;
        int drift = (index % 2 ? -1 : 1) * (150 - age) / 24;
        eye->setPos(cx - eye->width / 2 + drift, top + CBC_ROW_STEP - rise);
      }
      requestRender();
    }

    bool advanceFlood(unsigned long now) {
      const CrossingRules &rules = CBC_RULES[mode];
      unsigned long elapsed = now - attemptStartMs;
      if (elapsed < rules.floodDelay) {
        int seconds = (rules.floodDelay - elapsed + 999) / 1000;
        if (seconds < warningSeconds) {
          warningSeconds = seconds;
          for (int i = 0; i < 4 - seconds; ++i)
            warnings[i]->setPos(spawnX(i) - 11, 306 - (3 - seconds)*2);
          requestRender();
          addSound(NOTE_A3, noteDurationMs(32, 800));
        }
      }
      // Start the first climb during the final warning. The original deadlines
      // still govern hits and traffic removal, even across skipped frames.
      if (elapsed < rules.floodDelay - rules.floodStep) return false;
      unsigned long progress = elapsed - (rules.floodDelay - rules.floodStep);
      unsigned long rows = progress / rules.floodStep;
      while (flooded < CBC_GOAL_ROW && (unsigned long)flooded < rows) {
        hideEdge();
        Avatar *band = floodBands[flooded];
        band->setFlipX((flooded & 1) != 0);
        band->setPos(0, SCREENHEIGHT - (flooded + 1) * CBC_ROW_STEP);
        band->requestRedraw();
        if (flooded > 0) {
          for (int j = 0; j < trafficCount(flooded - 1); ++j)
            traffic[flooded - 1][j]->setPos(0, SCREENHEIGHT);
        }
        ++flooded;
        requestRender();
      }
      if (playerRow < flooded) return true;
      if (flooded < CBC_GOAL_ROW) growEdge(progress % rules.floodStep, rules.floodStep);
      return false;
    }

    void resetRound(unsigned long now) {
      clearFlood();
      suppressInputUntilMs = now + 150;
      state = CBC_STATE_READY;
      attemptsLeft = CBC_START_ATTEMPTS;
      dodged = 0;
      for (bool &taken : collected) taken = false;
      shield = leafTaken = false;
      protectedRow = -1;
      arrival->setPos(0, SCREENHEIGHT);
      door->setPos(0, SCREENHEIGHT);
      layoutWalls();
      placePickups();
      // Full repaint first: it wipes the previous round's sprites, and the
      // redraw flags set below then bring everything back on the next render.
      drawBackgroundAsset(&catbus_cross_bg);
      layoutTraffic();
      resetPlayer();
      drawScore();
      showBanner("READY");
    }

    void beginPlay(unsigned long now) {
      startAttempt(now);
      roundStartMs = now;
      hideBanner();
      addSound(NOTE_C5, noteDurationMs(8, 800));
      addSound(NOTE_E5, noteDurationMs(16, 800));
    }

    void onHit(unsigned long now) {
      shield = false;
      protectedRow = -1;
      leaf->setPos(0, SCREENHEIGHT);
      attemptsLeft--;
      addSound(NOTE_A3, noteDurationMs(8, 700));
      addSound(NOTE_E3, noteDurationMs(8, 700));

      if (attemptsLeft <= 0) {
        loseRound();
        return;
      }

      state = CBC_STATE_HIT;
      hitUntilMs = now + CBC_HIT_HOLD_MS;
      resetPlayer();
      drawScore();
      showBanner(attemptsLeft == 2 ? "OOPS" : "LAST");
    }

    // Drawn straight to the TFT under the sprite banner. Flush the pending
    // avatar moves first, otherwise the next renderScene() would repaint Mei's
    // old footprint straight through the pill. After that the board is frozen,
    // and starting another round repaints the whole background anyway.
    void showEndHint() {
      renderScene();
      uint16_t bg = rgb565(46, 32, 18);
      _tft->fillRoundRect(30, CBC_HINT_Y, SCREENWIDTH - 60, CBC_HINT_H, 6, bg);
      _tft->setTextDatum(MC_DATUM);
      _tft->setTextColor(rgb565(255, 226, 150), bg);
      _tft->drawString("Tap for difficulty", SCREENWIDTH / 2, CBC_HINT_Y + CBC_HINT_H / 2, 2);
      _tft->setTextDatum(TL_DATUM);
    }

    void boardBus(unsigned long now) {
      unsigned long ms = now - boardingMs;
      if (ms < 800) {
        arrival->setPos(-56.0f + 144 * ms / 800.0f, 33);
      } else if (ms < 1550) {
        arrival->setPos(88, 33);
        door->setPos(106, 40);
        player->setPos(0, SCREENHEIGHT);
      } else if (ms < 2350) {
        door->setPos(0, SCREENHEIGHT);
        arrival->setPos(88 + 152 * (ms - 1550) / 800.0f, 33);
      } else {
        player->setPos(0, SCREENHEIGHT);
        door->setPos(0, SCREENHEIGHT);
        arrival->setPos(0, SCREENHEIGHT);
        requestRender();
        winRound();
        return;
      }
      requestRender();
    }

    void winRound() {
      state = CBC_STATE_WON;
      int reward = (4 + attemptsLeft * 2) * CBC_RULES[mode].multiplier;
      for (bool taken : collected) if (taken) reward += 2;
      GameResult::report(GAME_RESULT_WIN, reward);
      mlLogGameEnd(SCENE_CAT_BUS_CROSS, GAME_RESULT_WIN, dodged, attemptsLeft,
                   (uint16_t)((millis() - roundStartMs) / 1000));
      addSound(NOTE_C5, noteDurationMs(8, 800));
      addSound(NOTE_E5, noteDurationMs(8, 800));
      addSound(NOTE_G5, noteDurationMs(8, 800));
      showBanner("GOAL!");
      showEndHint();
    }

    void loseRound() {
      state = CBC_STATE_LOST;
      GameResult::report(GAME_RESULT_LOSS, 0);
      mlLogGameEnd(SCENE_CAT_BUS_CROSS, GAME_RESULT_LOSS, dodged, 0,
                   (uint16_t)((millis() - roundStartMs) / 1000));
      addSound(NOTE_A3, noteDurationMs(4, 600));
      resetPlayer();
      drawScore();
      showBanner("OVER");
      showEndHint();
    }
};

#endif
