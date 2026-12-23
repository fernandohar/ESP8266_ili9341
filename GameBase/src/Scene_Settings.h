#ifndef _SCENE_SETTINGS_H_
#define _SCENE_SETTINGS_H_

#include <Arduino.h>
#include "GameScene.h"
#include "GameSceneIds.h"
#include "Input.h"
#include "TouchInput.h"
#include "TouchCalibration.h"
#include "PetSave.h"

// Touch or Right opens Sound. Left still calibrates from the main page.
class Scene_Settings : public GameScene {
  public:
    Scene_Settings(TFT_eSPI *tft) {
      GameScene::_tft = tft;
    }

    void update(boolean isTouching, boolean *needChangeScene, int *nextSceneIndex) {
      const GameInput &input = Input::current();

      if (input.homePressed) {
        *needChangeScene = true;
        *nextSceneIndex = SCENE_PET_TOTORO;
        return;
      }

      uint16_t touchX = 0, touchY = 0;
      bool tap = isTouching && !wasTouching && millis() > suppressTouchUntilMs &&
                 getTouchPoint(_tft, &touchX, &touchY);
      wasTouching = isTouching;
      bool inColumn = tap && touchX >= BTN_X && touchX < BTN_X + BTN_W;
      if (soundPage) {
        if (input.leftPressed || (inColumn && touchY >= 238 && touchY < 280)) {
          initScene();
        } else if (inColumn && touchY >= 58 && touchY < 220) {
          int row = (touchY - 58) / 54;
          if ((touchY - 58) % 54 < 44) {
            if (row < 2 && touchX >= BTN_X + 44 && touchX < BTN_X + BTN_W - 44)
              return;
            bool saved = row == 2 ? SoundPlayer::togglePitch()
              : SoundPlayer::adjustVolume(soundOption(row), touchX < SCREENWIDTH / 2 ? -1 : 1);
            drawSoundPage(saved);
          }
        }
        return;
      }
      if (input.rightPressed || (inColumn && touchY >= 46 && touchY < 87)) {
        resetArmed = false;
        soundPage = true;
        drawSoundPage(true);
        return;
      }

#if !defined(WOKWI_CAP_TOUCH)
      // Auto-disarm the factory-reset confirm if the second tap never comes.
      if (resetArmed && millis() > resetArmedUntilMs) {
        resetArmed = false;
        drawResetButton(bgColor());
      }

      // Physical trigger: Left button re-runs calibration even without touch.
      if (input.leftPressed) {
        calibrate();
        return;
      }

      if (!tap) return;
#if defined(TINYML_GESTURE_LOG)
      if (inGestureButton(touchX, touchY)) {
        *needChangeScene = true;
        *nextSceneIndex = SCENE_GESTURE_CAPTURE;
        return;
      }
#endif
      if (inCalButton(touchX, touchY)) calibrate();
      else if (inResetButton(touchX, touchY)) handleResetTap();
#endif
    }

    // Static screen: everything is drawn in initScene(), so per-frame render is a no-op.
    void render() {}

    void initScene() {
      soundPage = false;
      _tft->setTextSize(1);
      wasTouching = false;
      suppressTouchUntilMs = millis() + 500;
      resetArmed = false;

      uint16_t bg = bgColor();
      setBackgroundColor(bg);
      _tft->fillScreen(bg);

      _tft->setTextDatum(MC_DATUM);
      _tft->setTextColor(TFT_WHITE, bg);
      _tft->drawString("Settings", SCREENWIDTH / 2, 23, 4);
      drawSoundButton(46, 41, "Sound", rgb565(38, 112, 92));

#if defined(TINYML_GESTURE_LOG)
      uint16_t gestureColor = rgb565(90, 140, 110);
      _tft->fillRoundRect(BTN_X, GESTURE_BTN_Y, BTN_W, GESTURE_BTN_H, 6, gestureColor);
      _tft->drawRoundRect(BTN_X, GESTURE_BTN_Y, BTN_W, GESTURE_BTN_H, 6, TFT_WHITE);
      _tft->setTextColor(TFT_WHITE, gestureColor);
      _tft->drawString("Gesture Capture", SCREENWIDTH / 2,
                       GESTURE_BTN_Y + GESTURE_BTN_H / 2, 2);
#endif

#if !defined(WOKWI_CAP_TOUCH)
      uint16_t btnColor = rgb565(70, 130, 180);
      _tft->fillRoundRect(BTN_X, BTN_Y, BTN_W, BTN_H, 8, btnColor);
      _tft->drawRoundRect(BTN_X, BTN_Y, BTN_W, BTN_H, 8, TFT_WHITE);
      _tft->setTextColor(TFT_WHITE, btnColor);
      _tft->drawString("Calibrate Touch", SCREENWIDTH / 2, BTN_Y + BTN_H / 2, 2);

      _tft->setTextColor(rgb565(180, 190, 210), bg);
      _tft->drawString("Left btn = Calibrate", SCREENWIDTH / 2, BTN_Y + BTN_H + 14, 2);
#else
      _tft->setTextColor(rgb565(180, 190, 210), bg);
      _tft->drawString("Calibration: HW only", SCREENWIDTH / 2, BTN_Y + BTN_H / 2, 2);
#endif

      drawResetButton(bg);

      _tft->setTextDatum(MC_DATUM);
      _tft->setTextColor(rgb565(180, 190, 210), bg);
      _tft->drawString("Home = Back", SCREENWIDTH / 2, SCREENHEIGHT - 18, 2);
      _tft->setTextDatum(TL_DATUM);
    }

    void destroyScene() {
      wasTouching = false;
      GameScene::destroyScene();
    }

  private:
    bool soundPage = false;

    static SoundPlayer::Option soundOption(int row) {
      static const SoundPlayer::Option options[] = {
        SoundPlayer::Music, SoundPlayer::Effects, SoundPlayer::HighPitch
      };
      return options[row];
    }

    void drawSoundButton(int y, int h, const char *text, uint16_t color) {
      _tft->fillRoundRect(BTN_X, y, BTN_W, h, 7, color);
      _tft->drawRoundRect(BTN_X, y, BTN_W, h, 7, TFT_WHITE);
      _tft->setTextColor(TFT_WHITE, color);
      _tft->drawString(text, SCREENWIDTH / 2, y + h / 2, 2);
    }

    void drawSoundPage(bool saved) {
      _tft->fillScreen(bgColor());
      _tft->setTextDatum(MC_DATUM);
      _tft->setTextColor(TFT_WHITE, bgColor());
      _tft->drawString("Sound", 120, 26, 4);
      const char *levels[] = {"OFF", "LOW", "MEDIUM", "HIGH"};
      const uint16_t green = rgb565(38,112,92);
      for (int i = 0; i < 2; ++i) {
        const int y = 58 + 54*i;
        const uint8_t level = SoundPlayer::volume(soundOption(i));
        for (int side = 0; side < 2; ++side) {
          int x = side ? BTN_X + BTN_W - 44 : BTN_X;
          uint16_t color = level == (side ? 3 : 0) ? rgb565(74,80,100) : green;
          _tft->fillRoundRect(x, y, 44, 44, 7, color);
          _tft->setTextColor(TFT_WHITE, color);
          _tft->drawString(side ? "+" : "-", x + 22, y + 22, 4);
        }
        _tft->setTextColor(TFT_WHITE, bgColor());
        _tft->drawString(i ? "Effects" : "Music", 120, y + 11, 2);
        _tft->drawString(levels[level], 120, y + 32, 2);
      }
      drawSoundButton(166, 44, SoundPlayer::enabled(SoundPlayer::HighPitch)
                      ? "Pitch   HIGH" : "Pitch   NORMAL", green);
      drawSoundButton(238, 42, "Back", rgb565(56,83,113));
      _tft->setTextColor(saved ? TFT_WHITE : TFT_RED, bgColor());
      _tft->drawString(saved ? "Home = Exit" : "Could not save", 120, 301, 2);
      _tft->setTextDatum(TL_DATUM);
    }

    static const int16_t BTN_X = 30;
#if defined(TINYML_GESTURE_LOG)
    static const int16_t BTN_Y = 130;
#else
    static const int16_t BTN_Y = 110;
#endif
    static const int16_t BTN_W = 180;
    static const int16_t BTN_H = 38;

    static const int16_t RESET_BTN_Y = 196;
    static const int16_t RESET_BTN_H = 52;

#if defined(TINYML_GESTURE_LOG)
    // Squeezed into the gap between the title and the calibrate button; only the
    // capture build has it.
    static const int16_t GESTURE_BTN_Y = 93;
    static const int16_t GESTURE_BTN_H = 30;
#endif

    // How long the factory-reset button stays "armed" waiting for the second
    // confirming tap before it disarms itself.
    static const unsigned long RESET_ARM_WINDOW_MS = 4000;

    boolean wasTouching = false;
    unsigned long suppressTouchUntilMs = 0;
    bool resetArmed = false;
    unsigned long resetArmedUntilMs = 0;

    uint16_t bgColor() {
      return rgb565(30, 34, 48);
    }

    // Redraws the factory-reset button in its current (armed/idle) state,
    // clearing the region first so changing captions don't leave residue.
    void drawResetButton(uint16_t bg) {
      _tft->fillRect(0, RESET_BTN_Y - 2, SCREENWIDTH, RESET_BTN_H + 34, bg);

      uint16_t color = resetArmed ? rgb565(200, 60, 60) : rgb565(120, 70, 82);
      _tft->fillRoundRect(BTN_X, RESET_BTN_Y, BTN_W, RESET_BTN_H, 8, color);
      _tft->drawRoundRect(BTN_X, RESET_BTN_Y, BTN_W, RESET_BTN_H, 8, TFT_WHITE);

      _tft->setTextDatum(MC_DATUM);
      _tft->setTextColor(TFT_WHITE, color);
      _tft->drawString(resetArmed ? "Tap again to confirm" : "Factory Reset",
                       SCREENWIDTH / 2, RESET_BTN_Y + RESET_BTN_H / 2, 2);

      _tft->setTextColor(resetArmed ? rgb565(255, 180, 180) : rgb565(180, 190, 210), bg);
      _tft->drawString(resetArmed ? "Erases pet + coins!" : "Erases all progress",
                       SCREENWIDTH / 2, RESET_BTN_Y + RESET_BTN_H + 16, 2);
      _tft->setTextDatum(TL_DATUM);
    }

#if defined(TINYML_GESTURE_LOG)
    bool inGestureButton(uint16_t x, uint16_t y) {
      return x >= BTN_X && x < (BTN_X + BTN_W) &&
             y >= GESTURE_BTN_Y && y < (GESTURE_BTN_Y + GESTURE_BTN_H);
    }
#endif

    bool inResetButton(uint16_t x, uint16_t y) {
      return x >= BTN_X && x < (BTN_X + BTN_W) &&
             y >= RESET_BTN_Y && y < (RESET_BTN_Y + RESET_BTN_H);
    }

    // Two-tap confirm: first tap arms, second tap within the window wipes.
    void handleResetTap() {
      if (!resetArmed) {
        resetArmed = true;
        resetArmedUntilMs = millis() + RESET_ARM_WINDOW_MS;
        addSound(NOTE_A4, noteDurationMs(16, 800));
        drawResetButton(bgColor());
      } else {
        doFactoryReset();
      }
    }

    void doFactoryReset() {
      PetSave::wipe();
      addSound(NOTE_C4, noteDurationMs(6, 700));
      addSound(NOTE_G3, noteDurationMs(4, 700));

      uint16_t bg = bgColor();
      _tft->fillScreen(bg);
      _tft->setTextDatum(MC_DATUM);
      _tft->setTextColor(rgb565(120, 230, 140), bg);
      _tft->drawString("Save wiped!", SCREENWIDTH / 2, SCREENHEIGHT / 2 - 12, 4);
      _tft->setTextColor(rgb565(180, 190, 210), bg);
      _tft->drawString("Restarting...", SCREENWIDTH / 2, SCREENHEIGHT / 2 + 22, 2);
      _tft->setTextDatum(TL_DATUM);
      delay(1000);

#if defined(ARDUINO_ARCH_ESP32)
      ESP.restart();
#else
      resetArmed = false;
      initScene();
#endif
    }

#if !defined(WOKWI_CAP_TOUCH)
    bool inCalButton(uint16_t x, uint16_t y) {
      return x >= BTN_X && x < (BTN_X + BTN_W) && y >= BTN_Y && y < (BTN_Y + BTN_H);
    }

    void calibrate() {
      uint16_t cal[5];
      TouchCalibration::run(_tft, cal);
      initScene();  // redraw the settings screen after the blocking calibration
    }
#endif
};

#endif
