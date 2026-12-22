#ifndef _SCENE_INITIALSETUP_H_
#define _SCENE_INITIALSETUP_H_

#include <Arduino.h>
#include "GameScene.h"
#include "GameSceneIds.h"
#include "Input.h"
#include "TouchInput.h"
#include "PetClock.h"
#include "PetSave.h"
#include "SpriteSheet.h"
#include "white_home.h"

#define SETUP_MIN_YEAR 2024
#define SETUP_MAX_YEAR 2099
// Holding a +/- or Left/Right steps once, waits, then repeats.
#define SETUP_REPEAT_DELAY_MS 450
#define SETUP_REPEAT_MS 90
// The white Totoro in the corner blinks now and then.
#define SETUP_BLINK_EVERY_MS 3600
#define SETUP_BLINK_MS 160

// Asks for the date and then the time before the pet home is shown, in two
// small pages styled after a toy handheld: pastel mint, chunky digits, and the
// white Totoro keeping you company. main.cpp starts here whenever the clock is
// not set: after a factory reset, and on every boot until an RTC is wired,
// since the software clock stops when the power does.
//
// Touch: +/- and the arrows step a value, tapping a value selects it, the big
// button moves on. Buttons: Left/Right step the highlighted value, Home moves
// to the next one and presses the big button once it is highlighted; Left on
// the button steps back. Static screen drawn on change, like Scene_Settings.
class Scene_InitialSetup : public GameScene {
  public:
    Scene_InitialSetup(TFT_eSPI *tft) {
      GameScene::_tft = tft;
    }

    void update(boolean isTouching, boolean *needChangeScene, int *nextSceneIndex) {
      const GameInput &input = Input::current();
      unsigned long now = millis();
      updateMascot(now);

      if (input.homePressed) {
        if (advance(needChangeScene, nextSceneIndex)) {
          return;
        }
      }

      if (isButton(selected)) {
        if (input.leftPressed) {
          select(selected == F_NEXT ? F_DAY : lastTimeField());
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
        int field = -1;
        int dir = 0;
        if (hitTest(x, y, &field, &dir)) {
          if (field == F_NEXT) {
            showPage(2);
          } else if (field == F_GO) {
            confirm(needChangeScene, nextSceneIndex);
            return;
          } else if (field == F_BACK) {
            showPage(1);
          } else if (field == F_AMPM) {
            select(F_AMPM);
            setPm(dir > 0);
          } else {
            select(field);
            if (dir != 0) {
              step(field, dir);
              touchField = field;
              touchDir = dir;
              touchHoldMs = now;
              touchRepeatMs = now;
            }
          }
        }
      } else if (havePoint && touchField >= 0 && repeatDue(now, touchHoldMs, touchRepeatMs)) {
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
      nextBlinkMs = millis() + SETUP_BLINK_EVERY_MS;
      blinking = false;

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

      setBackgroundColor(bgColor());
      showPage(1);
    }

    void destroyScene() {
      wasTouching = false;
      GameScene::destroyScene();
    }

  private:
    // Selectable things, in Home-button order. BACK is touch-only.
    enum Field {
      F_YEAR = 0,
      F_MONTH,
      F_DAY,
      F_NEXT,
      F_HOUR,
      F_MINUTE,
      F_AMPM,
      F_GO,
      F_BACK
    };

    // Page 1: one row per value, with - and + bubbles either side.
    static const int16_t ROW_Y0 = 56;
    static const int16_t ROW_PITCH = 62;
    static const int16_t ROW_BOX_X = 58;
    static const int16_t ROW_BOX_W = 124;
    static const int16_t BOX_H = 56;
    static const int16_t STEP_R = 20;
    static const int16_t MINUS_CX = 30;
    static const int16_t PLUS_CX = 210;

    // Page 2: hour and minute side by side, arrows above and below.
    static const int16_t TIME_BOX_Y = 98;
    static const int16_t TIME_BOX_W = 80;
    static const int16_t HOUR_X = 28;
    static const int16_t MINUTE_X = 132;
    static const int16_t ARROW_W = 56;
    static const int16_t ARROW_H = 28;
    static const int16_t AMPM_Y = 204;
    static const int16_t AMPM_W = 64;
    static const int16_t AMPM_H = 32;
    static const int16_t AM_X = 52;
    static const int16_t PM_X = 124;

    // Shared bottom strip: Totoro, its speech bubble, the big button.
    static const int16_t MASCOT_X = 14;
    static const int16_t MASCOT_Y = 262;
    static const uint8_t MASCOT_REGION = 3;  // stand, as in Scene_PetTotoro
    static const int16_t BUBBLE_X = 62;
    static const int16_t BUBBLE_Y = 242;
    static const int16_t BUBBLE_W = 166;
    static const int16_t BUBBLE_H = 26;
    static const int16_t BTN_X = 104;
    static const int16_t BTN_Y = 276;
    static const int16_t BTN_W = 124;
    static const int16_t BTN_H = 36;
    static const int16_t BACK_CX = 80;
    static const int16_t BACK_CY = 294;
    static const int16_t BACK_R = 15;

    uint16_t year = SETUP_MIN_YEAR;
    uint8_t month = 1;
    uint8_t day = 1;
    uint8_t hour = 0;
    uint8_t minute = 0;
    int page = 1;
    int selected = F_YEAR;

    boolean wasTouching = false;
    unsigned long suppressTouchUntilMs = 0;
    int touchField = -1;
    int touchDir = 0;
    unsigned long touchHoldMs = 0;
    unsigned long touchRepeatMs = 0;
    unsigned long buttonHoldMs = 0;
    unsigned long buttonRepeatMs = 0;
    unsigned long nextBlinkMs = 0;
    bool blinking = false;

    // Palette borrowed from the mint toy handhelds: mint screen, lavender
    // outlines, pink buttons, butter yellow for whatever is selected.
    static uint16_t bgColor() { return rgb565(222, 244, 236); }
    static uint16_t dotColor() { return rgb565(244, 252, 248); }
    static uint16_t ink() { return rgb565(104, 84, 170); }
    static uint16_t softEdge() { return rgb565(176, 160, 226); }
    static uint16_t paper() { return rgb565(255, 255, 255); }
    static uint16_t picked() { return rgb565(255, 232, 140); }
    static uint16_t pinkFill() { return rgb565(252, 212, 216); }
    static uint16_t pinkEdge() { return rgb565(214, 140, 160); }
    static uint16_t pinkInk() { return rgb565(176, 84, 116); }

    static bool isButton(int f) { return f == F_NEXT || f == F_GO; }

    static int lastTimeField() {
#if PET_CLOCK_24H
      return F_MINUTE;
#else
      return F_AMPM;
#endif
    }

    static bool repeatDue(unsigned long now, unsigned long holdMs, unsigned long lastMs) {
      return now - holdMs >= SETUP_REPEAT_DELAY_MS && now - lastMs >= SETUP_REPEAT_MS;
    }

    static int wrap(int value, int lo, int hi) {
      if (value < lo) return hi;
      if (value > hi) return lo;
      return value;
    }

    static bool inRect(uint16_t x, uint16_t y, int16_t rx, int16_t ry, int16_t rw, int16_t rh) {
      return (int16_t)x >= rx && (int16_t)x < rx + rw && (int16_t)y >= ry && (int16_t)y < ry + rh;
    }

    static bool inCircle(uint16_t x, uint16_t y, int16_t cx, int16_t cy, int16_t r) {
      int32_t dx = (int32_t)x - cx;
      int32_t dy = (int32_t)y - cy;
      return dx * dx + dy * dy <= (int32_t)r * r;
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

    // ---- navigation ---------------------------------------------------------

    // Home: next value, or press the big button. True when the scene is done.
    bool advance(boolean *needChangeScene, int *nextSceneIndex) {
      if (selected == F_NEXT) {
        showPage(2);
      } else if (selected == F_GO) {
        confirm(needChangeScene, nextSceneIndex);
        return true;
      } else if (selected == lastTimeField()) {
        select(F_GO);
      } else {
        select(selected + 1);
      }
      return false;
    }

    void showPage(int p) {
      page = p;
      selected = (p == 1) ? F_YEAR : F_HOUR;
      touchField = -1;
      drawPage();
      addSound(p == 1 ? NOTE_E5 : NOTE_G5, noteDurationMs(16, 900));
    }

    bool hitTest(uint16_t x, uint16_t y, int *field, int *dir) {
      if (inRect(x, y, BTN_X, BTN_Y - 4, BTN_W, BTN_H + 8)) {
        *field = page == 1 ? F_NEXT : F_GO;
        return true;
      }
      if (page == 2 && inCircle(x, y, BACK_CX, BACK_CY, BACK_R + 6)) {
        *field = F_BACK;
        return true;
      }
      if (page == 1) {
        for (int f = F_YEAR; f <= F_DAY; f++) {
          int16_t rowY = ROW_Y0 + f * ROW_PITCH;
          if ((int16_t)y < rowY - 3 || (int16_t)y >= rowY + BOX_H + 3) {
            continue;
          }
          *field = f;
          *dir = (int16_t)x < ROW_BOX_X - 4 ? -1 : ((int16_t)x >= ROW_BOX_X + ROW_BOX_W + 4 ? 1 : 0);
          return true;
        }
        return false;
      }
#if !PET_CLOCK_24H
      if (inRect(x, y, AM_X - 6, AMPM_Y - 6, PM_X + AMPM_W - AM_X + 12, AMPM_H + 12)) {
        *field = F_AMPM;
        *dir = (int16_t)x >= (AM_X + PM_X + AMPM_W) / 2 ? 1 : -1;
        return true;
      }
#endif
      for (int f = F_HOUR; f <= F_MINUTE; f++) {
        int16_t bx = f == F_HOUR ? HOUR_X : MINUTE_X;
        if ((int16_t)x < bx - 6 || (int16_t)x >= bx + TIME_BOX_W + 6) {
          continue;
        }
        int16_t top = TIME_BOX_Y - 6 - ARROW_H - 4;
        int16_t bottom = TIME_BOX_Y + BOX_H + 6 + ARROW_H + 4;
        if ((int16_t)y < top || (int16_t)y >= bottom) {
          continue;
        }
        *field = f;
        *dir = (int16_t)y < TIME_BOX_Y - 3 ? 1 : ((int16_t)y >= TIME_BOX_Y + BOX_H + 3 ? -1 : 0);
        return true;
      }
      return false;
    }

    void select(int f) {
      if (f == selected) {
        return;
      }
      int previous = selected;
      selected = f;
      drawSelectable(previous);
      drawSelectable(selected);
      addSound(NOTE_E5, noteDurationMs(32, 900));
    }

    void step(int f, int dir) {
      switch (f) {
        case F_YEAR:
          year = wrap(year + dir, SETUP_MIN_YEAR, SETUP_MAX_YEAR);
          break;
        case F_MONTH:
          month = wrap(month + dir, 1, 12);
          break;
        case F_DAY:
          day = wrap(day + dir, 1, civilDaysInMonth(year, month));
          break;
        case F_HOUR:
#if PET_CLOCK_24H
          hour = wrap(hour + dir, 0, 23);
#else
          // Stays on the same side of noon; the AM/PM pills flip it.
          hour = (hour >= 12 ? 12 : 0) + (wrap(hour % 12 + dir, 0, 11));
#endif
          break;
        case F_MINUTE:
          minute = wrap(minute + dir, 0, 59);
          break;
        case F_AMPM:
          setPm(hour < 12);
          return;
        default:
          return;
      }
      drawValue(f);
      if (f <= F_DAY) {
        // A shorter month (or a non-leap February) pulls the day back in range.
        uint8_t dim = civilDaysInMonth(year, month);
        if (day > dim) {
          day = dim;
          drawValue(F_DAY);
        }
      }
      drawBubble();
      addSound(NOTE_C6, noteDurationMs(64, 900));
    }

    void setPm(bool pm) {
      if (pm == (hour >= 12)) {
        return;
      }
      hour = pm ? hour + 12 : hour - 12;
      drawAmPm();
      drawBubble();
      addSound(NOTE_C6, noteDurationMs(64, 900));
    }

    void confirm(boolean *needChangeScene, int *nextSceneIndex) {
      CivilTime t = {year, month, day, hour, minute, 0};
      PetClock::setEpoch(civilToEpoch(t));
      addSound(NOTE_C5, noteDurationMs(16, 900));
      addSound(NOTE_E5, noteDurationMs(16, 900));
      addSound(NOTE_G5, noteDurationMs(16, 900));
      addSound(NOTE_C6, noteDurationMs(8, 900));
      // The scene change saves, which records the new time in NVS.
      *needChangeScene = true;
      *nextSceneIndex = SCENE_PET_TOTORO;
    }

    // ---- drawing --------------------------------------------------------------

    // Mint with a faint grid of white dots, like the toy's screen print.
    static bool isDot(int16_t x, int16_t y) {
      if (y < 4 || (y - 4) % 12 >= 2) {
        return false;
      }
      int16_t shift = (((y - 4) / 12) & 1) ? 6 : 0;
      return x >= 4 + shift && (x - 4 - shift) % 12 < 2;
    }

    void drawBackdrop() {
      _tft->fillScreen(bgColor());
      for (int16_t y = 4; y < SCREENHEIGHT; y += 12) {
        int16_t shift = ((y / 12) & 1) ? 6 : 0;
        for (int16_t x = 4 + shift; x < SCREENWIDTH; x += 12) {
          _tft->fillRect(x, y, 2, 2, dotColor());
        }
      }
    }

    void drawPage() {
      drawBackdrop();

      _tft->fillRoundRect(18, 8, SCREENWIDTH - 36, 38, 19, paper());
      _tft->drawRoundRect(18, 8, SCREENWIDTH - 36, 38, 19, softEdge());
      _tft->drawRoundRect(19, 9, SCREENWIDTH - 38, 36, 18, softEdge());
      _tft->setTextDatum(MC_DATUM);
      _tft->setTextColor(ink());
      _tft->drawString(page == 1 ? "What day is it?" : "What time is it?", SCREENWIDTH / 2, 28, 4);

      if (page == 1) {
        for (int f = F_YEAR; f <= F_DAY; f++) {
          int16_t cy = ROW_Y0 + f * ROW_PITCH + BOX_H / 2;
          drawStepBubble(MINUS_CX, cy, false);
          drawStepBubble(PLUS_CX, cy, true);
          drawValue(f);
        }
      } else {
        for (int f = F_HOUR; f <= F_MINUTE; f++) {
          drawArrow(f, 1);
          drawArrow(f, -1);
          drawValue(f);
        }
        _tft->fillCircle(SCREENWIDTH / 2, TIME_BOX_Y + 18, 5, ink());
        _tft->fillCircle(SCREENWIDTH / 2, TIME_BOX_Y + 38, 5, ink());
        drawAmPm();
        drawBack();
      }

      drawMascot(0);
      drawBubble();
      drawBigButton();
      _tft->setTextDatum(TL_DATUM);
    }

    void drawSelectable(int f) {
      if (isButton(f)) {
        drawBigButton();
      } else if (f == F_AMPM) {
        drawAmPm();
      } else {
        drawValue(f);
      }
    }

    void drawStepBubble(int16_t cx, int16_t cy, bool plus) {
      _tft->fillCircle(cx, cy + 2, STEP_R, pinkEdge());
      _tft->fillCircle(cx, cy, STEP_R, pinkFill());
      _tft->drawCircle(cx, cy, STEP_R, pinkEdge());
      _tft->fillRoundRect(cx - 8, cy - 2, 16, 5, 2, pinkInk());
      if (plus) {
        _tft->fillRoundRect(cx - 2, cy - 8, 5, 16, 2, pinkInk());
      }
    }

    void drawArrow(int f, int dir) {
      int16_t bx = f == F_HOUR ? HOUR_X : MINUTE_X;
      int16_t x = bx + (TIME_BOX_W - ARROW_W) / 2;
      int16_t y = dir > 0 ? TIME_BOX_Y - 6 - ARROW_H : TIME_BOX_Y + BOX_H + 6;
      _tft->fillRoundRect(x, y + 2, ARROW_W, ARROW_H, 14, pinkEdge());
      _tft->fillRoundRect(x, y, ARROW_W, ARROW_H, 14, pinkFill());
      int16_t cx = x + ARROW_W / 2;
      if (dir > 0) {
        _tft->fillTriangle(cx - 9, y + 19, cx + 9, y + 19, cx, y + 8, pinkInk());
      } else {
        _tft->fillTriangle(cx - 9, y + 9, cx + 9, y + 9, cx, y + 20, pinkInk());
      }
    }

    void valueRect(int f, int16_t *x, int16_t *y, int16_t *w) {
      if (f <= F_DAY) {
        *x = ROW_BOX_X;
        *y = ROW_Y0 + f * ROW_PITCH;
        *w = ROW_BOX_W;
      } else {
        *x = f == F_HOUR ? HOUR_X : MINUTE_X;
        *y = TIME_BOX_Y;
        *w = TIME_BOX_W;
      }
    }

    void formatValue(int f, char *buf, size_t cap) {
      switch (f) {
        case F_YEAR: snprintf(buf, cap, "%04u", year); break;
        case F_MONTH: snprintf(buf, cap, "%s", civilMonthShort(month)); break;
        case F_DAY: snprintf(buf, cap, "%u", day); break;
#if PET_CLOCK_24H
        case F_HOUR: snprintf(buf, cap, "%02u", hour); break;
#else
        case F_HOUR: snprintf(buf, cap, "%u", hour % 12 == 0 ? 12 : hour % 12); break;
#endif
        default: snprintf(buf, cap, "%02u", minute); break;
      }
    }

    // A chunky double-size number in a soft card; the selected card turns
    // butter yellow with a thick outline.
    void drawValue(int f) {
      if ((page == 1) != (f <= F_DAY)) {
        return;
      }
      int16_t x, y, w;
      valueRect(f, &x, &y, &w);
      bool on = (f == selected);
      uint16_t edge = on ? ink() : softEdge();
      _tft->fillRoundRect(x, y + 3, w, BOX_H, 14, softEdge());
      _tft->fillRoundRect(x, y, w, BOX_H, 14, on ? picked() : paper());
      _tft->drawRoundRect(x, y, w, BOX_H, 14, edge);
      _tft->drawRoundRect(x + 1, y + 1, w - 2, BOX_H - 2, 13, edge);
      if (on) {
        _tft->drawRoundRect(x + 2, y + 2, w - 4, BOX_H - 4, 12, edge);
      }
      char buf[6];
      formatValue(f, buf, sizeof(buf));
      _tft->setTextDatum(MC_DATUM);
      _tft->setTextSize(2);
      _tft->setTextColor(ink());
      _tft->drawString(buf, x + w / 2, y + BOX_H / 2 + 2, 4);
      _tft->setTextSize(1);
      _tft->setTextDatum(TL_DATUM);
    }

    void drawPill(int16_t x, const char *label, bool chosen, bool focused) {
      _tft->fillRoundRect(x, AMPM_Y + 2, AMPM_W, AMPM_H, 16, softEdge());
      _tft->fillRoundRect(x, AMPM_Y, AMPM_W, AMPM_H, 16, chosen ? (focused ? picked() : ink()) : paper());
      _tft->drawRoundRect(x, AMPM_Y, AMPM_W, AMPM_H, 16, chosen ? ink() : softEdge());
      _tft->setTextDatum(MC_DATUM);
      _tft->setTextColor(chosen && !focused ? paper() : ink());
      _tft->drawString(label, x + AMPM_W / 2, AMPM_Y + AMPM_H / 2 + 1, 4);
      _tft->setTextDatum(TL_DATUM);
    }

    void drawAmPm() {
#if !PET_CLOCK_24H
      if (page != 2) {
        return;
      }
      _tft->fillRect(AM_X - 2, AMPM_Y - 2, PM_X + AMPM_W - AM_X + 4, AMPM_H + 6, bgColor());
      bool focused = (selected == F_AMPM);
      drawPill(AM_X, "AM", hour < 12, focused);
      drawPill(PM_X, "PM", hour >= 12, focused);
#endif
    }

    void drawBack() {
      _tft->fillCircle(BACK_CX, BACK_CY + 2, BACK_R, softEdge());
      _tft->fillCircle(BACK_CX, BACK_CY, BACK_R, paper());
      _tft->drawCircle(BACK_CX, BACK_CY, BACK_R, softEdge());
      _tft->fillTriangle(BACK_CX + 4, BACK_CY - 7, BACK_CX + 4, BACK_CY + 7, BACK_CX - 6, BACK_CY,
                         ink());
    }

    void drawBigButton() {
      bool on = isButton(selected);
      uint16_t fill = on ? picked() : rgb565(150, 128, 214);
      _tft->fillRoundRect(BTN_X, BTN_Y + 3, BTN_W, BTN_H, 18, ink());
      _tft->fillRoundRect(BTN_X, BTN_Y, BTN_W, BTN_H, 18, fill);
      _tft->drawRoundRect(BTN_X, BTN_Y, BTN_W, BTN_H, 18, ink());
      _tft->setTextDatum(MC_DATUM);
      _tft->setTextColor(on ? ink() : paper());
      _tft->drawString(page == 1 ? "Next" : "Let's go!", BTN_X + BTN_W / 2, BTN_Y + BTN_H / 2 + 1,
                       4);
      _tft->setTextDatum(TL_DATUM);
    }

    // Totoro chats about whatever was just picked.
    void drawBubble() {
      char text[24];
      if (page == 1) {
        static const char *const kDays[7] = {"Sunday", "Monday", "Tuesday", "Wednesday",
                                             "Thursday", "Friday", "Saturday"};
        CivilTime t = {year, month, day, 0, 0, 0};
        snprintf(text, sizeof(text), "Ooh, a %s!", kDays[civilWeekday(civilToEpoch(t))]);
      } else if (hour >= 5 && hour < 12) {
        snprintf(text, sizeof(text), "Good morning!");
      } else if (hour >= 12 && hour < 17) {
        snprintf(text, sizeof(text), "Good afternoon!");
      } else if (hour >= 17 && hour < 21) {
        snprintf(text, sizeof(text), "Good evening!");
      } else {
        snprintf(text, sizeof(text), "Sleepy time... zzz");
      }

      _tft->fillRect(BUBBLE_X - 8, BUBBLE_Y - 2, BUBBLE_W + 10, BUBBLE_H + 4, bgColor());
      _tft->fillRoundRect(BUBBLE_X, BUBBLE_Y, BUBBLE_W, BUBBLE_H, 12, paper());
      _tft->drawRoundRect(BUBBLE_X, BUBBLE_Y, BUBBLE_W, BUBBLE_H, 12, softEdge());
      _tft->fillTriangle(BUBBLE_X + 1, BUBBLE_Y + 10, BUBBLE_X + 1, BUBBLE_Y + 20, BUBBLE_X - 7,
                         BUBBLE_Y + 22, paper());
      _tft->drawLine(BUBBLE_X, BUBBLE_Y + 10, BUBBLE_X - 7, BUBBLE_Y + 22, softEdge());
      _tft->drawLine(BUBBLE_X - 7, BUBBLE_Y + 22, BUBBLE_X, BUBBLE_Y + 20, softEdge());
      _tft->setTextDatum(MC_DATUM);
      _tft->setTextColor(ink());
      _tft->drawString(text, BUBBLE_X + BUBBLE_W / 2, BUBBLE_Y + BUBBLE_H / 2 + 1, 2);
      _tft->setTextDatum(TL_DATUM);
    }

    // The home screen's white Totoro, composited straight from PROGMEM over
    // the dotted backdrop. Eye variant 2 is its blink.
    void drawMascot(uint8_t eyeVariant) {
      const SpriteAsset *asset = &white_home;
      SpriteSheetRegion body = SpriteSheet::readRegion(white_homeRegions, MASCOT_REGION);
      SpriteSheetRegion eye = SpriteSheet::readRegion(
          white_homeRegions, pgm_read_byte(&white_homeEyeBase[MASCOT_REGION]) + eyeVariant);
      int16_t eyeX = pgm_read_byte(&white_homeEyeOffsetX[MASCOT_REGION]);
      int16_t eyeY = pgm_read_byte(&white_homeEyeOffsetY[MASCOT_REGION]);
      uint16_t w = body.width;
      if (w > SCREENWIDTH) {
        return;
      }
      uint16_t *line = renderbuf[0];
      for (uint16_t r = 0; r < body.height; r++) {
        int16_t sy = MASCOT_Y + r;
        for (uint16_t c = 0; c < w; c++) {
          int16_t sx = MASCOT_X + c;
          line[c] = isDot(sx, sy) ? dotColor() : bgColor();
          if (spriteAssetMaskBit(asset, body.x + c, body.y + r)) {
            line[c] = spriteAssetPixelRgb565(asset, body.x + c, body.y + r);
          }
          int16_t ex = (int16_t)c - eyeX;
          int16_t ey = (int16_t)r - eyeY;
          if (ex >= 0 && ey >= 0 && ex < (int16_t)eye.width && ey < (int16_t)eye.height &&
              spriteAssetMaskBit(asset, eye.x + ex, eye.y + ey)) {
            line[c] = spriteAssetPixelRgb565(asset, eye.x + ex, eye.y + ey);
          }
        }
        _tft->pushImage(MASCOT_X, sy, w, 1, line);
      }
    }

    void updateMascot(unsigned long now) {
      if (!blinking && (long)(now - nextBlinkMs) >= 0) {
        blinking = true;
        drawMascot(2);
        nextBlinkMs = now + SETUP_BLINK_MS;
      } else if (blinking && (long)(now - nextBlinkMs) >= 0) {
        blinking = false;
        drawMascot(0);
        nextBlinkMs = now + SETUP_BLINK_EVERY_MS + random(0, 1200);
      }
    }
};

#endif
