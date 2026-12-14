#include "clock_time.h"

enum { HOUR_SECONDS = 3600, DAY_SECONDS = 86400 };

static int houston_offset(const struct tm *utc)
{
    const int year = utc->tm_year + 1900;
    const int leap = year % 4 == 0 && (year % 100 != 0 || year % 400 == 0);
    const int jan_weekday = (utc->tm_wday + 7 - utc->tm_yday % 7) % 7;
    const int march = 59 + leap, november = 304 + leap;
    const int start = march + (7 - (jan_weekday + march) % 7) % 7 + 7;
    const int end = november + (7 - (jan_weekday + november) % 7) % 7;
    // Houston switches at 08:00 UTC in March and 07:00 UTC in November.
    const int hour = utc->tm_yday * 24 + utc->tm_hour;
    return hour >= start * 24 + 8 && hour < end * 24 + 7 ? -5 : -6;
}

bool clock_times(time_t utc, struct tm local[ZONE_COUNT])
{
    if (!gmtime_r(&utc, &local[ICELAND])) {
        return false;
    }
    const time_t houston = utc + houston_offset(&local[ICELAND]) * HOUR_SECONDS;
    const time_t bangkok = utc + 7 * HOUR_SECONDS;
    return gmtime_r(&houston, &local[HOUSTON]) && gmtime_r(&bangkok, &local[BANGKOK]);
}

time_t clock_next_alarm(time_t utc, int hour, int minute, int last_day)
{
    struct tm zones[ZONE_COUNT];
    if (!clock_times(utc, zones)) {
        return -1;
    }
    const time_t houston = utc + houston_offset(&zones[ICELAND]) * HOUR_SECONDS;
    const time_t midnight = houston - (houston % DAY_SECONDS + DAY_SECONDS) % DAY_SECONDS;

    // Try both offsets so the repeated fall-back hour is handled explicitly.
    for (int delta = 0; delta <= 2; ++delta) {
        time_t best = -1;
        for (int offset = -6; offset <= -5; ++offset) {
            const time_t candidate = midnight + delta * DAY_SECONDS + (hour - offset) * HOUR_SECONDS + minute * 60;
            if (candidate <= utc || !clock_times(candidate, zones)) {
                continue;
            }
            const struct tm *actual = &zones[HOUSTON];
            if (actual->tm_hour == hour && actual->tm_min == minute &&
                actual->tm_year * 366 + actual->tm_yday != last_day &&
                (best == -1 || candidate < best)) {
                best = candidate;
            }
        }
        if (best != -1) {
            return best;
        }
    }
    return -1;
}
