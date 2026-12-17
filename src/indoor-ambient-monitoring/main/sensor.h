#pragma once

#include <stdint.h>

#include "esp_err.h"
#include "iam.h"
#include "sdkconfig.h"

esp_err_t sensor_init(void);
esp_err_t sensor_read(sensor_data_t *data);
uint8_t sensor_id(void);

#if CONFIG_IAM_DEEP_SLEEP
esp_err_t sensor_read_forced(sensor_data_t *data);
#endif
