#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "esp_netif_ip_addr.h"
#include "iam.h"

void serial_debug_initiate(void);
void serial_debug_sensor_success(uint8_t sensor_id);
void serial_debug_sensor_data(const sensor_data_t *data);
void serial_debug_wifi_connecting(unsigned attempt);
void serial_debug_wifi_connection_success(const esp_ip4_addr_t *ip, bool reestablished);
void serial_debug_wifi_lost_connection(int reason);
void serial_debug_mqtt_connecting(void);
void serial_debug_mqtt_connection_success(void);
void serial_debug_mqtt_lost_connection(void);
void serial_debug_mqtt_reestablished_connection(void);
