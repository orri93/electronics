#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "esp_err.h"
#include "iam.h"

esp_err_t display_init(void);
void display_sensor_failure(uint8_t sensor_id);
void display_wifi_connecting(void);
void display_wifi_connection_success(const char *ip);
void display_update(bool wifi_connected, bool mqtt_connected, const char *ip,
                    const sensor_data_t *data);
