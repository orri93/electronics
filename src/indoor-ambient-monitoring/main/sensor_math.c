#include <stddef.h>

#include "sensor_math.h"

bool bme280_compensate(const bme280_calibration_t *calibration, uint32_t adc_temperature,
                       uint32_t adc_pressure, uint16_t adc_humidity, sensor_data_t *result) {
  if (calibration == NULL || result == NULL || calibration->dig_p1 == 0) {
    return false;
  }

  int32_t var1 = ((((int32_t)(adc_temperature >> 3) - ((int32_t)calibration->dig_t1 << 1)) *
                   calibration->dig_t2) >>
                  11);
  int32_t var2 = (((((int32_t)(adc_temperature >> 4) - calibration->dig_t1) *
                    ((int32_t)(adc_temperature >> 4) - calibration->dig_t1)) >>
                   12) *
                  calibration->dig_t3) >>
                 14;
  const int32_t t_fine = var1 + var2;
  const int32_t temperature_centi_c = (t_fine * 5 + 128) >> 8;

  int64_t pressure_var1 = (int64_t)t_fine - 128000;
  int64_t pressure_var2 = pressure_var1 * pressure_var1 * calibration->dig_p6;
  pressure_var2 += (pressure_var1 * calibration->dig_p5) * 131072;
  pressure_var2 += (int64_t)calibration->dig_p4 * 34359738368LL;
  pressure_var1 = ((pressure_var1 * pressure_var1 * calibration->dig_p3) >> 8) +
                  ((pressure_var1 * calibration->dig_p2) * 4096);
  pressure_var1 = (((((int64_t)1 << 47) + pressure_var1) * calibration->dig_p1) >> 33);
  if (pressure_var1 == 0) {
    return false;
  }

  int64_t pressure = 1048576 - adc_pressure;
  pressure = (((pressure * 2147483648LL) - pressure_var2) * 3125) / pressure_var1;
  pressure_var1 = ((int64_t)calibration->dig_p9 * (pressure >> 13) * (pressure >> 13)) >> 25;
  pressure_var2 = ((int64_t)calibration->dig_p8 * pressure) >> 19;
  pressure =
      ((pressure + pressure_var1 + pressure_var2) >> 8) + ((int64_t)calibration->dig_p7 * 16);

  int64_t humidity = t_fine - 76800;
  humidity = (((((int64_t)adc_humidity << 14) - ((int64_t)calibration->dig_h4 * 1048576) -
                ((int64_t)calibration->dig_h5 * humidity)) +
               16384) >>
              15) *
             (((((((humidity * calibration->dig_h6) >> 10) *
                  (((humidity * calibration->dig_h3) >> 11) + 32768)) >>
                 10) +
                2097152) *
                   calibration->dig_h2 +
               8192) >>
              14);
  humidity -= (((((humidity >> 15) * (humidity >> 15)) >> 7) * calibration->dig_h1) >> 4);
  if (humidity < 0) {
    humidity = 0;
  } else if (humidity > 419430400) {
    humidity = 419430400;
  }

  result->temperature = temperature_centi_c / 100.0F;
  result->pressure = (float)pressure / 256.0F;
  result->humidity = (float)(humidity >> 12) / 1024.0F;
  return true;
}
