#pragma once

#include <stdbool.h>
#include <time.h>
#include "esp_err.h"

esp_err_t ds3232_init(void);
esp_err_t ds3232_read(time_t *utc);
esp_err_t ds3232_write(time_t utc);
esp_err_t ds3232_set_alarm(time_t utc);
esp_err_t ds3232_disable_alarm(void);
bool ds3232_alarm_pending(void);
