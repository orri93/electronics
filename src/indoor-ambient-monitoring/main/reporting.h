#pragma once

#include <stdbool.h>

#include "esp_err.h"
#include "iam.h"

esp_err_t reporting_init(void);
bool reporting_is_connected(void);
void report_sensor_data(const sensor_data_t *data);
