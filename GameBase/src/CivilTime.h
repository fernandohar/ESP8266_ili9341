#ifndef _CIVILTIME_H_
#define _CIVILTIME_H_

#include <stdint.h>

// Calendar <-> epoch conversion with no Arduino or RTClib dependency, so the
// software clock works without an RTC and tools/check_civil_time.cpp can test
// it on the host. Epochs are seconds since 1970-01-01 00:00 in *local* time
// (no time zone), the same convention RTClib's DateTime::unixtime() uses for
// a DS3231 set to wall-clock time.
struct CivilTime {
  uint16_t year;
  uint8_t month;   // 1-12
  uint8_t day;     // 1-31
  uint8_t hour;    // 0-23
  uint8_t minute;  // 0-59
  uint8_t second;  // 0-59
};

inline bool civilIsLeapYear(uint16_t year) {
  return (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
}

inline uint8_t civilDaysInMonth(uint16_t year, uint8_t month) {
  static const uint8_t kDays[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
  if (month < 1 || month > 12) {
    return 31;
  }
  return (month == 2 && civilIsLeapYear(year)) ? 29 : kDays[month - 1];
}

// Howard Hinnant's days_from_civil / civil_from_days, restricted to years
// >= 1970 so every intermediate stays non-negative and fits in 32 bits.
inline uint32_t civilDaysFromDate(uint16_t year, uint8_t month, uint8_t day) {
  const uint32_t y = (uint32_t)year - (month <= 2 ? 1 : 0);
  const uint32_t era = y / 400;
  const uint32_t yoe = y - era * 400;
  const uint32_t mp = month > 2 ? month - 3 : month + 9;
  const uint32_t doy = (153 * mp + 2) / 5 + day - 1;
  const uint32_t doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return era * 146097 + doe - 719468;
}

inline uint32_t civilToEpoch(const CivilTime &t) {
  return civilDaysFromDate(t.year, t.month, t.day) * 86400UL +
         (uint32_t)t.hour * 3600UL + (uint32_t)t.minute * 60UL + t.second;
}

inline CivilTime civilFromEpoch(uint32_t epoch) {
  CivilTime t;
  uint32_t days = epoch / 86400UL;
  uint32_t secs = epoch % 86400UL;
  t.hour = secs / 3600;
  t.minute = (secs % 3600) / 60;
  t.second = secs % 60;

  const uint32_t z = days + 719468;
  const uint32_t era = z / 146097;
  const uint32_t doe = z - era * 146097;
  const uint32_t yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
  const uint32_t doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
  const uint32_t mp = (5 * doy + 2) / 153;
  t.day = doy - (153 * mp + 2) / 5 + 1;
  t.month = mp < 10 ? mp + 3 : mp - 9;
  t.year = yoe + era * 400 + (t.month <= 2 ? 1 : 0);
  return t;
}

// 0 = Sunday. 1970-01-01 was a Thursday.
inline uint8_t civilWeekday(uint32_t epoch) {
  return (uint8_t)((epoch / 86400UL + 4) % 7);
}

inline const char *civilWeekdayShort(uint8_t weekday) {
  static const char *const kNames[7] = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};
  return kNames[weekday % 7];
}

inline const char *civilMonthShort(uint8_t month) {
  static const char *const kNames[12] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun",
                                         "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
  return (month >= 1 && month <= 12) ? kNames[month - 1] : "???";
}

#endif
