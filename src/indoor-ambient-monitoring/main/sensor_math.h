#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "iam.h"

typedef struct {
  uint16_t dig_t1;
  int16_t dig_t2;
  int16_t dig_t3;
  uint16_t dig_p1;
  int16_t dig_p2;
  int16_t dig_p3;
  int16_t dig_p4;
  int16_t dig_p5;
  int16_t dig_p6;
  int16_t dig_p7;
  int16_t dig_p8;
  int16_t dig_p9;
  uint8_t dig_h1;
  int16_t dig_h2;
  uint8_t dig_h3;
  int16_t dig_h4;
  int16_t dig_h5;
  int8_t dig_h6;
} bme280_calibration_t;

bool bme280_compensate(const bme280_calibration_t *calibration, uint32_t adc_temperature,
                       uint32_t adc_pressure, uint16_t adc_humidity, sensor_data_t *result);
