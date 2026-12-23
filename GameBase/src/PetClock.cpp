#include "PetClock.h"
#include "Board.h"

#if PET_USE_RTC
#include <Wire.h>
#include <RTClib.h>
static RTC_DS3231 rtc;
static bool rtcReady = false;
static bool rtcValid = false;
#endif

static bool softSet = false;
static uint32_t softEpoch = 0;
static unsigned long softMillis = 0;

void PetClock::begin() {
#if PET_USE_RTC
#if defined(I2C_SDA_PIN)
  Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);
#else
  Wire.begin();
#endif
  rtcReady = rtc.begin(&Wire);
  // A DS3231 that lost power keeps counting from garbage, so it only counts as
  // set once the setup screen writes a fresh time into it.
  rtcValid = rtcReady && !rtc.lostPower();
#endif
}

bool PetClock::available() {
#if PET_USE_RTC
  return rtcReady;
#else
  return false;
#endif
}

bool PetClock::isSet() {
#if PET_USE_RTC
  if (rtcValid) {
    return true;
  }
#endif
  return softSet;
}

uint32_t PetClock::nowEpoch() {
#if PET_USE_RTC
  if (rtcReady) {
    return rtc.now().unixtime();
  }
#endif
  if (!softSet) {
    return 0;
  }
  // Fold whole elapsed seconds into the base on every read, so millis()
  // wrapping after ~49 days never loses time.
  unsigned long elapsed = millis() - softMillis;
  uint32_t secs = elapsed / 1000UL;
  softEpoch += secs;
  softMillis += secs * 1000UL;
  return softEpoch;
}

CivilTime PetClock::now() {
  return civilFromEpoch(nowEpoch());
}

void PetClock::setEpoch(uint32_t epoch) {
  softEpoch = epoch;
  softMillis = millis();
  softSet = true;
#if PET_USE_RTC
  if (rtcReady) {
    rtc.adjust(DateTime(epoch));
    rtcValid = true;
  }
#endif
}
