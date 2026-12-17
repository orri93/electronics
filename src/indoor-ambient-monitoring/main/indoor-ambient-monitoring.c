#include <stdio.h>

#include "esp_err.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "nvs_flash.h"

#include "iam.h"
#include "reporting.h"
#include "sensor.h"
#include "serialdebug.h"
#include "sdkconfig.h"
#include "wifi.h"

#if CONFIG_IAM_DEEP_SLEEP
#include "esp_check.h"
#include "esp_sleep.h"
#elif CONFIG_IAM_DISPLAY
#include "display.h"
#endif

static const char *TAG = "indoor-ambient-monitoring";

#if CONFIG_IAM_DEEP_SLEEP
enum {
  REPORT_ATTEMPT_TIMEOUT_US = 30000000,
};

static esp_err_t report_once(void) {
  const int64_t deadline_us = esp_timer_get_time() + REPORT_ATTEMPT_TIMEOUT_US;
  ESP_RETURN_ON_FALSE(CONFIG_IAM_WIFI_SSID[0] != '\0' && CONFIG_IAM_MQTT_SERVER[0] != '\0',
                      ESP_ERR_INVALID_STATE, TAG,
                      "Deep-sleep reporting requires a Wi-Fi SSID and an MQTT broker");
  ESP_RETURN_ON_ERROR(nvs_flash_init(), TAG, "initialize NVS");
  ESP_RETURN_ON_ERROR(wifi_init(), TAG, "initialize Wi-Fi");

  sensor_data_t data;
  ESP_RETURN_ON_ERROR(sensor_init(), TAG, "initialize BME280 (chip ID 0x%02x)", sensor_id());
  serial_debug_sensor_success(sensor_id());
  ESP_RETURN_ON_ERROR(sensor_read_forced(&data), TAG, "take BME280 measurement");
  serial_debug_sensor_data(&data);

  while (!wifi_is_connected()) {
    ESP_RETURN_ON_FALSE(esp_timer_get_time() < deadline_us, ESP_ERR_TIMEOUT, TAG,
                        "Timed out waiting for Wi-Fi and an IP address");
    wifi_retry_if_due();
    vTaskDelay(1);
  }

  ESP_RETURN_ON_FALSE(esp_timer_get_time() < deadline_us, ESP_ERR_TIMEOUT, TAG,
                      "Report deadline reached before starting MQTT");
  ESP_RETURN_ON_ERROR(reporting_init(), TAG, "start MQTT");
  while (!reporting_is_connected()) {
    ESP_RETURN_ON_FALSE(wifi_is_connected() && !reporting_connection_failed(), ESP_FAIL, TAG,
                        "Disconnected before MQTT was ready");
    ESP_RETURN_ON_FALSE(esp_timer_get_time() < deadline_us, ESP_ERR_TIMEOUT, TAG,
                        "Timed out waiting for MQTT");
    vTaskDelay(1);
  }

  ESP_RETURN_ON_FALSE(esp_timer_get_time() < deadline_us, ESP_ERR_TIMEOUT, TAG,
                      "Report deadline reached before publishing");
  const int message_id = reporting_enqueue_measurements(&data);
  ESP_RETURN_ON_FALSE(message_id >= 0, ESP_FAIL, TAG, "Could not queue MQTT measurements");
  while (esp_timer_get_time() < deadline_us && wifi_is_connected() &&
         !reporting_connection_failed() && !reporting_is_acknowledged(message_id)) {
    vTaskDelay(1);
  }
  ESP_RETURN_ON_FALSE(reporting_is_acknowledged(message_id),
                      esp_timer_get_time() >= deadline_us ? ESP_ERR_TIMEOUT : ESP_FAIL, TAG,
                      "No MQTT acknowledgment for measurement message %d", message_id);
  return ESP_OK;
}

void app_main(void) {
  serial_debug_initiate();
  if (report_once() == ESP_OK) {
    ESP_LOGI(TAG, "Measurement acknowledged by MQTT broker.");
  }
  ESP_ERROR_CHECK_WITHOUT_ABORT(reporting_stop());
  ESP_ERROR_CHECK_WITHOUT_ABORT(wifi_stop());
  const uint64_t sleep_us = (uint64_t)CONFIG_IAM_SLEEP_INTERVAL_SECONDS * 1000000;
  ESP_LOGI(TAG, "Entering deep sleep for %d s.", CONFIG_IAM_SLEEP_INTERVAL_SECONDS);
  ESP_ERROR_CHECK(esp_sleep_enable_timer_wakeup(sleep_us));
  esp_deep_sleep_start();
}
#else
enum {
  SENSOR_RETRY_INTERVAL_MS = 5000,
  LOOP_DELAY_MS = 100,
};

void app_main(void) {
  ESP_ERROR_CHECK(nvs_flash_init());
  serial_debug_initiate();

#if CONFIG_IAM_DISPLAY
  ESP_ERROR_CHECK(display_init());
  display_wifi_connecting();
#endif

  sensor_data_t sensor_data = {0};
  esp_err_t sensor_err = sensor_init();
  bool sensor_ready = sensor_err == ESP_OK;
  bool sensor_data_valid = false;
  int64_t next_sensor_retry_us = esp_timer_get_time() + (int64_t)SENSOR_RETRY_INTERVAL_MS * 1000;

  if (sensor_ready) {
    serial_debug_sensor_success(sensor_id());
  } else {
    ESP_LOGE(TAG, "BME280 initialization failed (chip ID 0x%02x, %s); retrying in %d ms.",
             sensor_id(), esp_err_to_name(sensor_err), SENSOR_RETRY_INTERVAL_MS);
#if CONFIG_IAM_DISPLAY
    display_sensor_failure(sensor_id());
#endif
  }

  ESP_ERROR_CHECK(wifi_init());
  ESP_ERROR_CHECK(reporting_init());

  int64_t now = esp_timer_get_time();
  int64_t next_sensor_read_us = now;
  int64_t next_report_us = now + (int64_t)CONFIG_IAM_REPORT_INTERVAL_MS * 1000;
#if CONFIG_IAM_DISPLAY
  int64_t next_display_us = now;
  bool was_wifi_connected = false;
#endif

  for (;;) {
    now = esp_timer_get_time();
    wifi_retry_if_due();

    if (!sensor_ready && now >= next_sensor_retry_us) {
      sensor_err = sensor_init();
      sensor_ready = sensor_err == ESP_OK;
      next_sensor_retry_us = now + (int64_t)SENSOR_RETRY_INTERVAL_MS * 1000;
      if (sensor_ready) {
        serial_debug_sensor_success(sensor_id());
        next_sensor_read_us = now;
      } else {
        ESP_LOGE(TAG, "BME280 initialization failed (chip ID 0x%02x, %s); retrying in %d ms.",
                 sensor_id(), esp_err_to_name(sensor_err), SENSOR_RETRY_INTERVAL_MS);
#if CONFIG_IAM_DISPLAY
        display_sensor_failure(sensor_id());
#endif
      }
    }

    if (sensor_ready && now >= next_sensor_read_us) {
      const esp_err_t err = sensor_read(&sensor_data);
      next_sensor_read_us = now + (int64_t)CONFIG_IAM_SENSOR_INTERVAL_MS * 1000;
      if (err == ESP_OK) {
        sensor_data_valid = true;
        serial_debug_sensor_data(&sensor_data);
      } else {
        sensor_data_valid = false;
        ESP_LOGW(TAG, "BME280 read failed: %s", esp_err_to_name(err));
      }
    }

    if (now >= next_report_us) {
      next_report_us = now + (int64_t)CONFIG_IAM_REPORT_INTERVAL_MS * 1000;
      if (reporting_is_connected() && sensor_data_valid) {
        report_sensor_data(&sensor_data);
      }
    }

#if CONFIG_IAM_DISPLAY
    if (now >= next_display_us) {
      const bool wifi_connected = wifi_is_connected();
      const bool mqtt_connected = reporting_is_connected();
      const esp_ip4_addr_t ip = wifi_ip();
      char ip_text[16];
      snprintf(ip_text, sizeof(ip_text), IPSTR, IP2STR(&ip));
      if (sensor_ready) {
        if (wifi_connected && !was_wifi_connected) {
          display_wifi_connection_success(ip_text);
        }
        display_update(wifi_connected, mqtt_connected, ip_text, &sensor_data);
      }
      was_wifi_connected = wifi_connected;
      next_display_us = now + 1000000;
    }
#endif

    vTaskDelay(pdMS_TO_TICKS(LOOP_DELAY_MS));
  }
}
#endif
