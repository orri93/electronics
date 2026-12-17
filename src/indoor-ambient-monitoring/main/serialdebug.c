#include "sdkconfig.h"

#include "esp_log.h"
#include "serialdebug.h"
#include "version_info.h"

#if CONFIG_IAM_SERIAL_DEBUG

static const char *TAG = "diag";

void serial_debug_initiate(void) {
  ESP_LOGI(TAG, "Indoor Ambient Monitoring");
  ESP_LOGI(TAG, "Firmware version %s, git %s, built %s", FIRMWARE_VERSION, FIRMWARE_GIT_REVISION,
           FIRMWARE_BUILD_TIME);
}

void serial_debug_sensor_success(uint8_t sensor_id) {
  ESP_LOGI(TAG, "A valid BME280 sensor found with SensorID: 0x%02x", sensor_id);
}

void serial_debug_sensor_data(const sensor_data_t *data) {
  ESP_LOGI(TAG, "Temperature = %.2f C, pressure = %.2f hPa, humidity = %.2f %%",
           (double)data->temperature, (double)(data->pressure / 100.0F), (double)data->humidity);
}

void serial_debug_wifi_connecting(unsigned attempt) {
  ESP_LOGI(TAG, "Connecting to Wi-Fi (attempt %u).", attempt);
}

void serial_debug_wifi_connection_success(const esp_ip4_addr_t *ip, bool reestablished) {
  ESP_LOGI(TAG, "Wi-Fi %s, IP address: " IPSTR, reestablished ? "re-established" : "connected",
           IP2STR(ip));
}

void serial_debug_wifi_lost_connection(int reason) {
  ESP_LOGW(TAG, "Wi-Fi connection lost (reason=%d).", reason);
}

void serial_debug_mqtt_connecting(void) {
  ESP_LOGI(TAG, "Connecting to MQTT broker.");
}

void serial_debug_mqtt_connection_success(void) {
  ESP_LOGI(TAG, "Connected to MQTT broker.");
}

void serial_debug_mqtt_lost_connection(void) {
  ESP_LOGW(TAG, "Lost connection to MQTT broker.");
}

void serial_debug_mqtt_reestablished_connection(void) {
  ESP_LOGI(TAG, "Re-established connection to MQTT broker.");
}

#else

void serial_debug_initiate(void) {
}
void serial_debug_sensor_success(uint8_t sensor_id) {
  (void)sensor_id;
}
void serial_debug_sensor_data(const sensor_data_t *data) {
  (void)data;
}
void serial_debug_wifi_connecting(unsigned attempt) {
  (void)attempt;
}
void serial_debug_wifi_connection_success(const esp_ip4_addr_t *ip, bool reestablished) {
  (void)ip;
  (void)reestablished;
}
void serial_debug_wifi_lost_connection(int reason) {
  (void)reason;
}
void serial_debug_mqtt_connecting(void) {
}
void serial_debug_mqtt_connection_success(void) {
}
void serial_debug_mqtt_lost_connection(void) {
}
void serial_debug_mqtt_reestablished_connection(void) {
}

#endif
