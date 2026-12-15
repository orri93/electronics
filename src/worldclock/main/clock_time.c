#include "clock_time.h"

enum { HOUR_SECONDS = 3600 };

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
