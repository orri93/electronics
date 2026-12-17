#pragma once

#include "esp_err.h"
#include "clock_time.h"

typedef enum {
  ALARM_HOUR,
  ALARM_MINUTE,
  ALARM_SOUND,
  BRIGHTNESS,
  ALARM_ENABLED,
  SETTING_COUNT
} clock_setting_t;

typedef struct {
  bool available;
  struct tm zone[ZONE_COUNT];
  int setting[SETTING_COUNT];
} clock_status_t;

void worldclock_status(clock_status_t *status);
esp_err_t worldclock_set(clock_setting_t setting, int value, int minute);
esp_err_t web_start(void);
