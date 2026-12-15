#pragma once

#include <stdbool.h>
#include <time.h>

enum { HOUSTON, BANGKOK, ICELAND, ZONE_COUNT };

bool clock_times(time_t utc, struct tm local[ZONE_COUNT]);
