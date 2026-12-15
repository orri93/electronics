#ifndef _WIN32
#define _POSIX_C_SOURCE 200809L
#endif

#include <assert.h>
#include <time.h>

#ifdef _WIN32
static struct tm *gmtime_r(const time_t *utc, struct tm *out)
{
    return gmtime_s(out, utc) == 0 ? out : NULL;
}
#endif

#include "../main/clock_time.c"

int main(void)
{
    struct tm zone[ZONE_COUNT];
    const time_t spring = 1772956800; // 2026-03-08 08:00 UTC
    assert(clock_times(spring - 1, zone));
    assert(zone[HOUSTON].tm_hour == 1 && zone[HOUSTON].tm_min == 59);
    assert(clock_times(spring, zone));
    assert(zone[HOUSTON].tm_hour == 3 && zone[HOUSTON].tm_min == 0);
    assert(zone[BANGKOK].tm_hour == 15 && zone[ICELAND].tm_hour == 8);

    const time_t autumn = 1793516400; // 2026-11-01 07:00 UTC
    assert(clock_times(autumn - 1, zone));
    assert(zone[HOUSTON].tm_hour == 1 && zone[HOUSTON].tm_min == 59);
    assert(clock_times(autumn, zone));
    assert(zone[HOUSTON].tm_hour == 1 && zone[HOUSTON].tm_min == 0);

    const time_t year_end = 1798761600; // 2027-01-01 00:00 UTC
    assert(clock_times(year_end, zone));
    assert(zone[HOUSTON].tm_mon == 11 && zone[HOUSTON].tm_mday == 31 && zone[HOUSTON].tm_hour == 18);
    assert(zone[BANGKOK].tm_mday == 1 && zone[BANGKOK].tm_hour == 7);
}
