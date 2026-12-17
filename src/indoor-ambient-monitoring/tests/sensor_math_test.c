#include <assert.h>
#include <math.h>
#include <stdio.h>

#include "sensor_math.h"

int main(void) {
  const bme280_calibration_t calibration = {
      .dig_t1 = 27504,
      .dig_t2 = 26435,
      .dig_t3 = -1000,
      .dig_p1 = 36477,
      .dig_p2 = -10685,
      .dig_p3 = 3024,
      .dig_p4 = 2855,
      .dig_p5 = 140,
      .dig_p6 = -7,
      .dig_p7 = 15500,
      .dig_p8 = -14600,
      .dig_p9 = 6000,
      .dig_h1 = 75,
      .dig_h2 = 362,
      .dig_h3 = 0,
      .dig_h4 = 334,
      .dig_h5 = 50,
      .dig_h6 = 30,
  };
  sensor_data_t result;

  assert(bme280_compensate(&calibration, 519888, 415148, 32257, &result));
  assert(fabsf(result.temperature - 25.08F) < 0.02F);
  assert(fabsf(result.pressure - 100653.25F) < 2.0F);
  assert(isfinite(result.humidity));
  assert(result.humidity >= 0.0F && result.humidity <= 100.0F);

  bme280_calibration_t invalid = calibration;
  invalid.dig_p1 = 0;
  assert(!bme280_compensate(&invalid, 519888, 415148, 32257, &result));
  puts("BME280 compensation tests passed.");
  return 0;
}
