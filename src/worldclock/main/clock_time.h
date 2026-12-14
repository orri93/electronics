#pragma once

#include <stdbool.h>
#include <time.h>

enum { HOUSTON, BANGKOK, ICELAND, ZONE_COUNT };

bool clock_times(time_t utc, struct tm local[ZONE_COUNT]);
time_t clock_next_alarm(time_t utc, int hour, int minute, int last_day);
