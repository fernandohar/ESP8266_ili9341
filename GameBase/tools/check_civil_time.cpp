// Host check for src/CivilTime.h: g++ -std=c++11 -o /tmp/cct tools/check_civil_time.cpp && /tmp/cct
#include "../src/CivilTime.h"
#include <cassert>
#include <cstdio>
#include <ctime>

int main() {
  assert(civilToEpoch({1970, 1, 1, 0, 0, 0}) == 0);
  assert(civilToEpoch({2000, 3, 1, 0, 0, 0}) == 951868800UL);
  assert(civilToEpoch({2026, 12, 21, 17, 17, 0}) == 1797873420UL);
  assert(civilWeekday(civilToEpoch({2026, 12, 21, 0, 0, 0})) == 1);  // Monday
  assert(civilDaysInMonth(2024, 2) == 29);
  assert(civilDaysInMonth(2100, 2) == 28);
  assert(civilDaysInMonth(2000, 2) == 29);

  // Every day from 1970 to 2105 round-trips and agrees with the C library.
  for (uint32_t day = 0; day < 49710; day++) {
    uint32_t epoch = day * 86400UL + (day * 7919UL) % 86400UL;
    CivilTime t = civilFromEpoch(epoch);
    assert(civilToEpoch(t) == epoch);
    time_t raw = (time_t)epoch;
    struct tm *g = gmtime(&raw);
    assert(t.year == g->tm_year + 1900 && t.month == g->tm_mon + 1 && t.day == g->tm_mday);
    assert(t.hour == g->tm_hour && t.minute == g->tm_min && t.second == g->tm_sec);
    assert(civilWeekday(epoch) == g->tm_wday);
    assert(t.day <= civilDaysInMonth(t.year, t.month));
  }
  printf("civil time ok\n");
  return 0;
}
