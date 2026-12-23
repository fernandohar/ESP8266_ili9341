#ifndef _PETCLOCK_H_
#define _PETCLOCK_H_

#include <Arduino.h>
#include "CivilTime.h"

// Set to 1 once a DS3231 RTC module is wired on I2C. While this is 0 there is
// no real-time source: offline / wall-clock decay is disabled and the game
// relies solely on powered-time decay. Flipping this to 1 also requires adding
// the RTClib dependency (see the note in platformio.ini) and DS3231 wiring.
// The totoro-rev-a build sets it from platformio.ini.
#ifndef PET_USE_RTC
#define PET_USE_RTC 0
#endif

// Never age/starve a pet by more than this many seconds of offline time in one
// catch-up, so a long unplug (or a clock jump) can't wipe it out instantly.
#define PET_OFFLINE_CAP_SECONDS (48UL * 3600UL)

// 0 shows 12-hour time with AM/PM on the home clock and the setup screen.
#define PET_CLOCK_24H 0

// The wall clock shown on the home screen and edited by the setup screen. With
// an RTC it reads the DS3231; without one it counts millis() from the time the
// player entered, so it is lost on every power-off.
class PetClock {
  public:
    static void begin();
    static bool available();        // true only when an RTC is present & running
    static bool isSet();            // true once the wall-clock time is known
    static uint32_t nowEpoch();     // local unix seconds, or 0 when not set
    static CivilTime now();         // only meaningful when isSet()
    static void setEpoch(uint32_t epoch);
};

#endif
