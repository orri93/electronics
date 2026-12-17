#pragma once

#include <stdbool.h>

#include "esp_err.h"
#include "iam.h"
#include "sdkconfig.h"

esp_err_t reporting_init(void);
bool reporting_is_connected(void);

#if CONFIG_IAM_DEEP_SLEEP
bool reporting_connection_failed(void);
int reporting_enqueue_measurements(const sensor_data_t *data);
bool reporting_is_acknowledged(int message_id);
esp_err_t reporting_stop(void);
#else
void report_sensor_data(const sensor_data_t *data);
#endif
