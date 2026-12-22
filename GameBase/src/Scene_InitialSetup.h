#ifndef _SCENE_INITIALSETUP_H_
#define _SCENE_INITIALSETUP_H_

#include <Arduino.h>
#include "GameScene.h"
#include "GameSceneIds.h"
#include "Input.h"
#include "TouchInput.h"
#include "PetClock.h"
#include "PetSave.h"

#define SETUP_MIN_YEAR 2024
#define SETUP_MAX_YEAR 2099
// Holding an arrow or Left/Right steps once, waits, then repeats.
#define SETUP_REPEAT_DELAY_MS 450
#define SETUP_REPEAT_MS 90

// Asks for the date and time before the pet home is shown. main.cpp starts here
// whenever the clock is not set: after a factory reset, and on every boot until
// an RTC is wired, since the software clock stops when the power does.
//
// Touch: the arrows above and below each field step it, tapping a field selects
// it, Done confirms. Buttons: Left/Right step the highlighted field, Home moves
// to the next field and confirms once Done is highlighted. Static screen drawn
// on change, like Scene_Settings.
class Scene_InitialSetup : public GameScene {
  public:
    Scene_InitialSetup(TFT_eSPI *tft) {
      GameScene::_tft = tft;
    }

    void update(boolean isTouching, boolean *needChangeScene, int *nextSceneIndex) {
      const GameInput &input = Input::current();
      unsigned long now = millis();

      if (input.homePressed) {
        if (selected == FIELD_DONE) {
          confirm(needChangeScene, nextSceneIndex);
          return;
        }
        select(selected + 1);
      }

      if (selected == FIELD_DONE) {
        if (input.leftPressed) {
          select(FIELD_MINUTE);
        }
      } else if (input.leftPressed || input.rightPressed) {
        step(selected, input.rightPressed ? 1 : -1);
        buttonHoldMs = now;
        buttonRepeatMs = now;
      } else if ((input.left != input.right) && repeatDue(now, buttonHoldMs, buttonRepeatMs)) {
        step(selected, input.right ? 1 : -1);
        buttonRepeatMs = now;
      }

      uint16_t x = 0;
      uint16_t y = 0;
      bool havePoint = isTouching && now > suppressTouchUntilMs && getTouchPoint(_tft, &x, &y);
      if (havePoint && !wasTouching) {
        touchField = -1;
        touchDir = 0;
        hitTest(x, y, &touchField, &touchDir);
        if (touchField == FIELD_DONE) {
          confirm(needChangeScene, nextSceneIndex);
          return;
        }
        if (touchField >= 0) {
          select(touchField);
          if (touchDir != 0) {
            step(touchField, touchDir);
          }
          touchHoldMs = now;
          touchRepeatMs = now;
        }
      } else if (havePoint && touchField >= 0 && touchDir != 0 &&
                 repeatDue(now, touchHoldMs, touchRepeatMs)) {
        step(touchField, touchDir);
        touchRepeatMs = now;
      } else if (!isTouching) {
        touchField = -1;
        touchDir = 0;
      }
      wasTouching = isTouching;
    }

    void render() {}

    void initScene() {
      wasTouching = false;
      suppressTouchUntilMs = millis() + 500;
      touchField = -1;
      touchDir = 0;
      selected = FIELD_YEAR;

      uint32_t epoch = PetClock::isSet() ? PetClock::nowEpoch() : PetSave::savedClockEpoch();
      if (epoch == 0) {
        epoch = buildEpoch();
      }
      CivilTime t = civilFromEpoch(epoch);
      year = constrain(t.year, SETUP_MIN_YEAR, SETUP_MAX_YEAR);
      month = t.month;
      day = min(t.day, civilDaysInMonth(year, month));
      hour = t.hour;
      minute = t.minute;

      uint16_t bg = bgColor();
      setBackgroundColor(bg);
      _tft->fillScreen(bg);

      _tft->setTextDatum(MC_DATUM);
      _tft->setTextColor(TFT_WHITE, bg);
      _tft->drawString("Hello!", SCREENWIDTH / 2, 18, 4);
      _tft->setTextColor(dimColor(), bg);
      _tft->drawString("What's the date and time?", SCREENWIDTH / 2, 42, 2);

      for (int f = FIELD_YEAR; f <= FIELD_MINUTE; f++) {
        drawArrow(f, -1);
        drawArrow(f, 1);
        drawField(f);
      }
      _tft->setTextColor(TFT_WHITE, bg);
      _tft->drawString("/", 96, DATE_BOX_Y + BOX_H / 2, 4);
      _tft->drawString("/", 168, DATE_BOX_Y + BOX_H / 2, 4);
      _tft->drawString(":", 101, TIME_BOX_Y + BOX_H / 2, 4);
      drawWeekday();
      drawAmPm();

      _tft->setTextColor(dimColor(), bg);
      _tft->drawString("L/R change   HOME next", SCREENWIDTH / 2, 270, 2);
      drawDone();
      _tft->setTextDatum(TL_DATUM);
    }

    void destroyScene() {
      wasTouching = false;
      GameScene::destroyScene();
    }

  private:
    enum Field {
      FIELD_YEAR = 0,
      FIELD_MONTH,
      FIELD_DAY,
      FIELD_HOUR,
      FIELD_MINUTE,
      FIELD_DONE
    };

    static const int16_t BOX_H = 32;
    static const int16_t ARROW_H = 24;
    static const int16_t ARROW_GAP = 4;
    static const int16_t DATE_BOX_Y = 86;
    static const int16_t TIME_BOX_Y = 200;
    static const int16_t DONE_X = 60;
    static const int16_t DONE_Y = 282;
    static const int16_t DONE_W = 120;
    static const int16_t DONE_H = 34;

    uint16_t year = SETUP_MIN_YEAR;
    uint8_t month = 1;
    uint8_t day = 1;
    uint8_t hour = 0;
    uint8_t minute = 0;
    int selected = FIELD_YEAR;

    boolean wasTouching = false;
    unsigned long suppressTouchUntilMs = 0;
    int touchField = -1;
    int touchDir = 0;
    unsigned long touchHoldMs = 0;
    unsigned long touchRepeatMs = 0;
    unsigned long buttonHoldMs = 0;
    unsigned long buttonRepeatMs = 0;

    static uint16_t bgColor() { return rgb565(30, 34, 48); }
    static uint16_t dimColor() { return rgb565(180, 190, 210); }

    static int16_t fieldX(int f) {
      static const int16_t kX[5] = {11, 107, 179, 40, 112};
      return kX[f];
    }

    static int16_t fieldW(int f) {
      return f == FIELD_YEAR ? 74 : 50;
    }

    static int16_t fieldY(int f) {
      return f <= FIELD_DAY ? DATE_BOX_Y : TIME_BOX_Y;
    }

    static int16_t arrowY(int f, int dir) {
      return dir > 0 ? fieldY(f) - ARROW_GAP - ARROW_H : fieldY(f) + BOX_H + ARROW_GAP;
    }

    static bool repeatDue(unsigned long now, unsigned long holdMs, unsigned long lastMs) {
      return now - holdMs >= SETUP_REPEAT_DELAY_MS && now - lastMs >= SETUP_REPEAT_MS;
    }

    static int wrap(int value, int lo, int hi) {
      if (value < lo) return hi;
      if (value > hi) return lo;
      return value;
    }

    // __DATE__ is "Mmm dd yyyy" and __TIME__ "hh:mm:ss": the firmware build time
    // is a much closer first guess than a fixed date.
    static uint32_t buildEpoch() {
      static const char kMonths[] = "JanFebMarAprMayJunJulAugSepOctNovDec";
      const char *date = __DATE__;
      const char *time = __TIME__;
      CivilTime t;
      t.month = 1;
      for (uint8_t m = 0; m < 12; m++) {
        if (strncmp(date, kMonths + m * 3, 3) == 0) {
          t.month = m + 1;
        }
      }
      t.day = (uint8_t)atoi(date + 4);
      t.year = (uint16_t)atoi(date + 7);
      t.hour = (uint8_t)atoi(time);
      t.minute = (uint8_t)atoi(time + 3);
      t.second = 0;
      return civilToEpoch(t);
    }

    void hitTest(uint16_t x, uint16_t y, int *field, int *dir) {
      if (x >= DONE_X && x < DONE_X + DONE_W && y >= DONE_Y - 4 && y < DONE_Y + DONE_H + 4) {
        *field = FIELD_DONE;
        return;
      }
      for (int f = FIELD_YEAR; f <= FIELD_MINUTE; f++) {
        if (x < fieldX(f) || x >= fieldX(f) + fieldW(f)) {
          continue;
        }
        // Each row's arrows and box are stacked with small gaps; split the gaps
        // so a slightly-off tap still lands on the nearest target.
        int16_t top = arrowY(f, 1) - 2;
        int16_t boxTop = fieldY(f) - ARROW_GAP / 2;
        int16_t boxBottom = fieldY(f) + BOX_H + ARROW_GAP / 2;
        int16_t bottom = arrowY(f, -1) + ARROW_H + 2;
        if ((int16_t)y < top || (int16_t)y >= bottom) {
          continue;
        }
        *field = f;
        *dir = (int16_t)y < boxTop ? 1 : ((int16_t)y >= boxBottom ? -1 : 0);
        return;
      }
    }

    void select(int f) {
      if (f > FIELD_DONE) {
        f = FIELD_DONE;
      }
      if (f == selected) {
        return;
      }
      int previous = selected;
      selected = f;
      redrawSelectable(previous);
      redrawSelectable(selected);
      addSound(NOTE_E5, noteDurationMs(32, 900));
    }

    void redrawSelectable(int f) {
      if (f == FIELD_DONE) {
        drawDone();
      } else {
        drawField(f);
      }
    }

    void step(int f, int dir) {
      switch (f) {
        case FIELD_YEAR:
          year = wrap(year + dir, SETUP_MIN_YEAR, SETUP_MAX_YEAR);
          break;
        case FIELD_MONTH:
          month = wrap(month + dir, 1, 12);
          break;
        case FIELD_DAY:
          day = wrap(day + dir, 1, civilDaysInMonth(year, month));
          break;
        case FIELD_HOUR:
          hour = wrap(hour + dir, 0, 23);
          break;
        case FIELD_MINUTE:
          minute = wrap(minute + dir, 0, 59);
          break;
        default:
          return;
      }
      drawField(f);
      if (f <= FIELD_DAY) {
        // A shorter month (or a non-leap February) pulls the day back in range.
        uint8_t dim = civilDaysInMonth(year, month);
        if (day > dim) {
          day = dim;
          drawField(FIELD_DAY);
        }
        drawWeekday();
      } else if (f == FIELD_HOUR) {
        drawAmPm();
      }
      addSound(NOTE_C6, noteDurationMs(64, 900));
    }

    void formatField(int f, char *buf, size_t cap) {
      switch (f) {
        case FIELD_YEAR: snprintf(buf, cap, "%04u", year); break;
        case FIELD_MONTH: snprintf(buf, cap, "%02u", month); break;
        case FIELD_DAY: snprintf(buf, cap, "%02u", day); break;
#if PET_CLOCK_24H
        case FIELD_HOUR: snprintf(buf, cap, "%02u", hour); break;
#else
        case FIELD_HOUR: snprintf(buf, cap, "%u", hour % 12 == 0 ? 12 : hour % 12); break;
#endif
        default: snprintf(buf, cap, "%02u", minute); break;
      }
    }

    void drawField(int f) {
      bool on = (f == selected);
      uint16_t fill = on ? rgb565(240, 200, 90) : rgb565(52, 58, 80);
      uint16_t ink = on ? rgb565(40, 34, 20) : TFT_WHITE;
      int16_t x = fieldX(f);
      int16_t w = fieldW(f);
      int16_t y = fieldY(f);
      _tft->fillRoundRect(x, y, w, BOX_H, 6, fill);
      _tft->drawRoundRect(x, y, w, BOX_H, 6, on ? TFT_WHITE : rgb565(90, 100, 130));
      char buf[6];
      formatField(f, buf, sizeof(buf));
      _tft->setTextDatum(MC_DATUM);
      _tft->setTextColor(ink, fill);
      _tft->drawString(buf, x + w / 2, y + BOX_H / 2 + 1, 4);
      _tft->setTextDatum(TL_DATUM);
    }

    void drawArrow(int f, int dir) {
      int16_t x = fieldX(f);
      int16_t w = fieldW(f);
      int16_t y = arrowY(f, dir);
      _tft->fillRoundRect(x, y, w, ARROW_H, 5, rgb565(44, 50, 70));
      int16_t cx = x + w / 2;
      uint16_t ink = rgb565(150, 175, 220);
      if (dir > 0) {
        _tft->fillTriangle(cx - 8, y + 17, cx + 8, y + 17, cx, y + 7, ink);
      } else {
        _tft->fillTriangle(cx - 8, y + 7, cx + 8, y + 7, cx, y + 17, ink);
      }
    }

    void drawWeekday() {
      static const char *const kDays[7] = {"Sunday", "Monday", "Tuesday", "Wednesday",
                                           "Thursday", "Friday", "Saturday"};
      CivilTime t = {year, month, day, 0, 0, 0};
      uint16_t bg = bgColor();
      _tft->fillRect(40, 150, SCREENWIDTH - 80, 16, bg);
      _tft->setTextDatum(MC_DATUM);
      _tft->setTextColor(dimColor(), bg);
      _tft->drawString(kDays[civilWeekday(civilToEpoch(t))], SCREENWIDTH / 2, 158, 2);
      _tft->setTextDatum(TL_DATUM);
    }

    void drawAmPm() {
#if !PET_CLOCK_24H
      uint16_t bg = bgColor();
      _tft->fillRect(168, TIME_BOX_Y, 56, BOX_H, bg);
      _tft->setTextDatum(MC_DATUM);
      _tft->setTextColor(TFT_WHITE, bg);
      _tft->drawString(hour < 12 ? "AM" : "PM", 196, TIME_BOX_Y + BOX_H / 2 + 1, 4);
      _tft->setTextDatum(TL_DATUM);
#endif
    }

    void drawDone() {
      bool on = (selected == FIELD_DONE);
      uint16_t fill = on ? rgb565(240, 200, 90) : rgb565(70, 130, 180);
      uint16_t ink = on ? rgb565(40, 34, 20) : TFT_WHITE;
      _tft->fillRoundRect(DONE_X, DONE_Y, DONE_W, DONE_H, 8, fill);
      _tft->drawRoundRect(DONE_X, DONE_Y, DONE_W, DONE_H, 8, TFT_WHITE);
      _tft->setTextDatum(MC_DATUM);
      _tft->setTextColor(ink, fill);
      _tft->drawString("Done", SCREENWIDTH / 2, DONE_Y + DONE_H / 2 + 1, 4);
      _tft->setTextDatum(TL_DATUM);
    }

    void confirm(boolean *needChangeScene, int *nextSceneIndex) {
      CivilTime t = {year, month, day, hour, minute, 0};
      PetClock::setEpoch(civilToEpoch(t));
      addSound(NOTE_C5, noteDurationMs(16, 900));
      addSound(NOTE_E5, noteDurationMs(16, 900));
      addSound(NOTE_G5, noteDurationMs(8, 900));
      // The scene change saves, which records the new time in NVS.
      *needChangeScene = true;
      *nextSceneIndex = SCENE_PET_TOTORO;
    }
};

#endif
