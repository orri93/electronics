#include <stdbool.h>
#include <string.h>

#include "driver/spi_master.h"
#include "esp_check.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "sdkconfig.h"
#include "sensor.h"
#include "sensor_math.h"

#if CONFIG_IAM_DEEP_SLEEP
#include "esp_timer.h"
#endif

enum {
  BME280_REG_ID = 0xD0,
  BME280_REG_RESET = 0xE0,
  BME280_REG_CTRL_HUM = 0xF2,
  BME280_REG_STATUS = 0xF3,
  BME280_REG_CTRL_MEAS = 0xF4,
  BME280_REG_CONFIG = 0xF5,
  BME280_REG_PRESS_MSB = 0xF7,
  BME280_REG_CALIB_T_P = 0x88,
  BME280_REG_CALIB_H1 = 0xA1,
  BME280_REG_CALIB_H2 = 0xE1,
  BME280_CHIP_ID = 0x60,
  BME280_RESET_VALUE = 0xB6,
  BME280_SPI_CLOCK_HZ = 1000000,
  BME280_CTRL_MEAS_X16 = 0xB4,
  BME280_MODE_FORCED = 0x01,
  BME280_MODE_NORMAL = 0x03,
  BME280_MODE_MASK = 0x03,
  BME280_FORCED_TIMEOUT_US = 150000,
};

static const char *TAG = "sensor";
static spi_device_handle_t sensor_spi;
static bool spi_bus_ready;
static uint8_t last_sensor_id;
static bme280_calibration_t calibration;

static esp_err_t read_registers(uint8_t reg, uint8_t *data, size_t length) {
  if (length > 24) {
    return ESP_ERR_INVALID_SIZE;
  }

  uint8_t tx[25] = {0};
  uint8_t rx[25] = {0};
  tx[0] = reg | 0x80;
  spi_transaction_t transaction = {
      .length = (length + 1) * 8,
      .tx_buffer = tx,
      .rx_buffer = rx,
  };
  const esp_err_t err = spi_device_polling_transmit(sensor_spi, &transaction);
  if (err == ESP_OK) {
    memcpy(data, rx + 1, length);
  }
  return err;
}

static esp_err_t write_register(uint8_t reg, uint8_t value) {
  spi_transaction_t transaction = {
      .length = 16,
      .flags = SPI_TRANS_USE_TXDATA,
      .tx_data = {(uint8_t)(reg & 0x7F), value},
  };
  return spi_device_polling_transmit(sensor_spi, &transaction);
}

static uint16_t read_u16_le(const uint8_t *data) {
  return (uint16_t)data[0] | ((uint16_t)data[1] << 8);
}

static int16_t read_i16_le(const uint8_t *data) {
  return (int16_t)read_u16_le(data);
}

static int16_t sign_extend_12(uint16_t value) {
  return (int16_t)((value & 0x0800) ? (value | 0xF000) : value);
}

static esp_err_t load_calibration(void) {
  uint8_t primary[24];
  uint8_t h1;
  uint8_t humidity[7];
  ESP_RETURN_ON_ERROR(read_registers(BME280_REG_CALIB_T_P, primary, sizeof(primary)), TAG,
                      "read temperature and pressure calibration");
  ESP_RETURN_ON_ERROR(read_registers(BME280_REG_CALIB_H1, &h1, 1), TAG,
                      "read humidity calibration H1");
  ESP_RETURN_ON_ERROR(read_registers(BME280_REG_CALIB_H2, humidity, sizeof(humidity)), TAG,
                      "read humidity calibration");

  calibration.dig_t1 = read_u16_le(&primary[0]);
  calibration.dig_t2 = read_i16_le(&primary[2]);
  calibration.dig_t3 = read_i16_le(&primary[4]);
  calibration.dig_p1 = read_u16_le(&primary[6]);
  calibration.dig_p2 = read_i16_le(&primary[8]);
  calibration.dig_p3 = read_i16_le(&primary[10]);
  calibration.dig_p4 = read_i16_le(&primary[12]);
  calibration.dig_p5 = read_i16_le(&primary[14]);
  calibration.dig_p6 = read_i16_le(&primary[16]);
  calibration.dig_p7 = read_i16_le(&primary[18]);
  calibration.dig_p8 = read_i16_le(&primary[20]);
  calibration.dig_p9 = read_i16_le(&primary[22]);
  calibration.dig_h1 = h1;
  calibration.dig_h2 = read_i16_le(&humidity[0]);
  calibration.dig_h3 = humidity[2];
  calibration.dig_h4 = sign_extend_12(((uint16_t)humidity[3] << 4) | (humidity[4] & 0x0F));
  calibration.dig_h5 = sign_extend_12(((uint16_t)humidity[5] << 4) | (humidity[4] >> 4));
  calibration.dig_h6 = (int8_t)humidity[6];
  return ESP_OK;
}

esp_err_t sensor_init(void) {
  if (!spi_bus_ready) {
    const spi_bus_config_t bus_config = {
        .mosi_io_num = 23,
        .miso_io_num = 19,
        .sclk_io_num = 18,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .max_transfer_sz = 25,
    };
    esp_err_t err = spi_bus_initialize(SPI3_HOST, &bus_config, SPI_DMA_CH_AUTO);
    if (err != ESP_OK) {
      ESP_LOGE(TAG, "initialize SPI bus: %s", esp_err_to_name(err));
      return err;
    }
    spi_bus_ready = true;
  }

  if (sensor_spi == NULL) {
    const spi_device_interface_config_t device_config = {
        .clock_speed_hz = BME280_SPI_CLOCK_HZ,
        .mode = 0,
        .spics_io_num = 5,
        .queue_size = 1,
    };
    const esp_err_t err = spi_bus_add_device(SPI3_HOST, &device_config, &sensor_spi);
    if (err != ESP_OK) {
      ESP_LOGE(TAG, "add BME280 SPI device: %s", esp_err_to_name(err));
      return err;
    }
  }

  esp_err_t err = read_registers(BME280_REG_ID, &last_sensor_id, 1);
  if (err != ESP_OK) {
    ESP_LOGE(TAG, "read BME280 chip ID: %s", esp_err_to_name(err));
    return err;
  }
  if (last_sensor_id != BME280_CHIP_ID) {
    return ESP_ERR_NOT_FOUND;
  }

  ESP_RETURN_ON_ERROR(write_register(BME280_REG_RESET, BME280_RESET_VALUE), TAG, "reset BME280");
  vTaskDelay(pdMS_TO_TICKS(10));
  ESP_RETURN_ON_ERROR(load_calibration(), TAG, "load calibration");
  ESP_RETURN_ON_ERROR(write_register(BME280_REG_CTRL_HUM, 0x05), TAG, "set humidity oversampling");
  ESP_RETURN_ON_ERROR(write_register(BME280_REG_CONFIG, 0x00), TAG, "set filter and standby");
#if !CONFIG_IAM_DEEP_SLEEP
  ESP_RETURN_ON_ERROR(
      write_register(BME280_REG_CTRL_MEAS, BME280_CTRL_MEAS_X16 | BME280_MODE_NORMAL), TAG,
      "set sensor mode");
#endif
  return ESP_OK;
}

esp_err_t sensor_read(sensor_data_t *data) {
  if (data == NULL || sensor_spi == NULL) {
    return ESP_ERR_INVALID_STATE;
  }

  uint8_t status;
  ESP_RETURN_ON_ERROR(read_registers(BME280_REG_STATUS, &status, 1), TAG, "read sensor status");
  if ((status & 0x01) != 0) {
    return ESP_ERR_INVALID_STATE;
  }

  uint8_t raw[8];
  ESP_RETURN_ON_ERROR(read_registers(BME280_REG_PRESS_MSB, raw, sizeof(raw)), TAG,
                      "read sensor values");
  const uint32_t adc_pressure =
      ((uint32_t)raw[0] << 12) | ((uint32_t)raw[1] << 4) | ((uint32_t)raw[2] >> 4);
  const uint32_t adc_temperature =
      ((uint32_t)raw[3] << 12) | ((uint32_t)raw[4] << 4) | ((uint32_t)raw[5] >> 4);
  const uint16_t adc_humidity = ((uint16_t)raw[6] << 8) | raw[7];
  if (!bme280_compensate(&calibration, adc_temperature, adc_pressure, adc_humidity, data)) {
    return ESP_ERR_INVALID_RESPONSE;
  }
  return ESP_OK;
}

#if CONFIG_IAM_DEEP_SLEEP
esp_err_t sensor_read_forced(sensor_data_t *data) {
  ESP_RETURN_ON_FALSE(data != NULL && sensor_spi != NULL, ESP_ERR_INVALID_STATE, TAG,
                      "BME280 is not ready for a forced read");
  ESP_RETURN_ON_ERROR(
      write_register(BME280_REG_CTRL_MEAS, BME280_CTRL_MEAS_X16 | BME280_MODE_FORCED), TAG,
      "trigger forced measurement");

  const int64_t deadline_us = esp_timer_get_time() + BME280_FORCED_TIMEOUT_US;
  do {
    uint8_t ctrl_meas;
    ESP_RETURN_ON_ERROR(read_registers(BME280_REG_CTRL_MEAS, &ctrl_meas, 1), TAG,
                        "read sensor mode");
    // Forced mode returns to sleep automatically once the new sample is ready.
    if ((ctrl_meas & BME280_MODE_MASK) == 0) {
      return sensor_read(data);
    }
    vTaskDelay(1);
  } while (esp_timer_get_time() < deadline_us);

  return ESP_ERR_TIMEOUT;
}
#endif

uint8_t sensor_id(void) {
  return last_sensor_id;
}
