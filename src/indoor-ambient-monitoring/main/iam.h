#pragma once

typedef struct {
  float temperature;
  float pressure;
  float humidity;
} sensor_data_t;

typedef enum {
  CONNECTION_STATUS_UNKNOWN,
  CONNECTION_STATUS_DISCONNECTED,
  CONNECTION_STATUS_CONNECTED
} connection_status_t;
