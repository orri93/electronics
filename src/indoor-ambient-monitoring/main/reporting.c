#include <stdatomic.h>
#include <stdio.h>

#include "esp_check.h"
#include "esp_event.h"
#include "esp_log.h"
#include "mqtt_client.h"

#include "format.h"
#include "reporting.h"
#include "sdkconfig.h"
#include "serialdebug.h"

static const char *TAG = "reporting";
static esp_mqtt_client_handle_t mqtt_client;
static atomic_bool mqtt_connected;
static bool ever_connected;
#if CONFIG_IAM_DEEP_SLEEP
enum { MQTT_NETWORK_TIMEOUT_MS = 3000 };

static bool mqtt_started;
static atomic_bool mqtt_connection_failed;
static atomic_int acknowledged_id = -1;
static char measurements_topic[160];
#else
static char temperature_topic[160];
static char pressure_topic[160];
static char humidity_topic[160];
static char control_topic[160];
#endif

static void mqtt_event_handler(void *handler_args, esp_event_base_t base, int32_t event_id,
                               void *event_data) {
  (void)handler_args;
  (void)base;
  const esp_mqtt_event_handle_t event = event_data;
  switch ((esp_mqtt_event_id_t)event_id) {
    case MQTT_EVENT_CONNECTED:
      atomic_store(&mqtt_connected, true);
      if (ever_connected) {
        serial_debug_mqtt_reestablished_connection();
      } else {
        serial_debug_mqtt_connection_success();
        ever_connected = true;
      }
#if !CONFIG_IAM_DEEP_SLEEP
      if (esp_mqtt_client_subscribe(mqtt_client, control_topic, 0) < 0) {
        ESP_LOGE(TAG, "failed to subscribe to %s", control_topic);
      }
#endif
      break;
    case MQTT_EVENT_DISCONNECTED:
#if CONFIG_IAM_DEEP_SLEEP
      atomic_store(&mqtt_connection_failed, true);
#endif
      if (atomic_exchange(&mqtt_connected, false)) {
        serial_debug_mqtt_lost_connection();
      }
      break;
#if CONFIG_IAM_DEEP_SLEEP
    case MQTT_EVENT_PUBLISHED:
      atomic_store(&acknowledged_id, event->msg_id);
      break;
#else
    case MQTT_EVENT_DATA:
      ESP_LOGI(TAG, "Message arrived on topic: %.*s", event->topic_len, event->topic);
      break;
#endif
    case MQTT_EVENT_ERROR:
      ESP_LOGW(TAG, "MQTT transport error.");
      break;
    default:
      break;
  }
}

esp_err_t reporting_init(void) {
  const char server[] = CONFIG_IAM_MQTT_SERVER;
  if (server[0] == '\0') {
    ESP_LOGW(TAG, "MQTT broker is not configured; reporting is disabled.");
    return ESP_OK;
  }
  if (CONFIG_IAM_DEVICE_ID[0] == '\0') {
    ESP_LOGE(TAG, "Device ID must not be empty when MQTT is configured.");
    return ESP_ERR_INVALID_ARG;
  }

  const char *client_id =
      CONFIG_IAM_MQTT_CLIENT_ID[0] != '\0' ? CONFIG_IAM_MQTT_CLIENT_ID : CONFIG_IAM_DEVICE_ID;
  const int uri_len = snprintf(NULL, 0, "mqtt://%s:%d", server, CONFIG_IAM_MQTT_PORT);
  if (uri_len < 0) {
    return ESP_FAIL;
  }
  char uri[256];
  if ((size_t)uri_len >= sizeof(uri)) {
    ESP_LOGE(TAG, "MQTT broker address is too long.");
    return ESP_ERR_INVALID_SIZE;
  }
  snprintf(uri, sizeof(uri), "mqtt://%s:%d", server, CONFIG_IAM_MQTT_PORT);

#if CONFIG_IAM_DEEP_SLEEP
  const int topic_len =
      snprintf(measurements_topic, sizeof(measurements_topic), "%s%s/measurements",
               CONFIG_IAM_MQTT_TOPIC_PREFIX, CONFIG_IAM_DEVICE_ID);
  ESP_RETURN_ON_FALSE(topic_len >= 0 && (size_t)topic_len < sizeof(measurements_topic),
                      ESP_ERR_INVALID_SIZE, TAG, "MQTT measurements topic is too long");
#else
  const int prefix_len = snprintf(temperature_topic, sizeof(temperature_topic), "%s%s/temperature",
                                  CONFIG_IAM_MQTT_TOPIC_PREFIX, CONFIG_IAM_DEVICE_ID);
  const int pressure_len = snprintf(pressure_topic, sizeof(pressure_topic), "%s%s/pressure",
                                    CONFIG_IAM_MQTT_TOPIC_PREFIX, CONFIG_IAM_DEVICE_ID);
  const int humidity_len = snprintf(humidity_topic, sizeof(humidity_topic), "%s%s/humidity",
                                    CONFIG_IAM_MQTT_TOPIC_PREFIX, CONFIG_IAM_DEVICE_ID);
  const int control_len = snprintf(control_topic, sizeof(control_topic), "%s%s/control",
                                   CONFIG_IAM_MQTT_TOPIC_PREFIX, CONFIG_IAM_DEVICE_ID);
  if (prefix_len < 0 || (size_t)prefix_len >= sizeof(temperature_topic) || pressure_len < 0 ||
      (size_t)pressure_len >= sizeof(pressure_topic) || humidity_len < 0 ||
      (size_t)humidity_len >= sizeof(humidity_topic) || control_len < 0 ||
      (size_t)control_len >= sizeof(control_topic)) {
    ESP_LOGE(TAG, "MQTT topic is too long.");
    return ESP_ERR_INVALID_SIZE;
  }
#endif

  const esp_mqtt_client_config_t config = {
      .broker.address.uri = uri,
      .credentials.client_id = client_id,
      .credentials.username = CONFIG_IAM_MQTT_USERNAME,
      .credentials.authentication.password = CONFIG_IAM_MQTT_PASSWORD,
#if CONFIG_IAM_DEEP_SLEEP
      .network.disable_auto_reconnect = true,
      .network.timeout_ms = MQTT_NETWORK_TIMEOUT_MS,
#else
      .network.reconnect_timeout_ms = 5000,
#endif
  };
  mqtt_client = esp_mqtt_client_init(&config);
  if (mqtt_client == NULL) {
    return ESP_ERR_NO_MEM;
  }
  ESP_RETURN_ON_ERROR(
      esp_mqtt_client_register_event(mqtt_client, ESP_EVENT_ANY_ID, mqtt_event_handler, NULL), TAG,
      "register MQTT event handler");
  serial_debug_mqtt_connecting();
#if CONFIG_IAM_DEEP_SLEEP
  ESP_RETURN_ON_ERROR(esp_mqtt_client_start(mqtt_client), TAG, "start MQTT client");
  mqtt_started = true;
  return ESP_OK;
#else
  return esp_mqtt_client_start(mqtt_client);
#endif
}

bool reporting_is_connected(void) {
  return atomic_load(&mqtt_connected);
}

#if CONFIG_IAM_DEEP_SLEEP
bool reporting_connection_failed(void) {
  return atomic_load(&mqtt_connection_failed);
}

int reporting_enqueue_measurements(const sensor_data_t *data) {
  char payload[128];
  const int len =
      snprintf(payload, sizeof(payload),
               "{\"temperature_c\":%.4f,\"pressure_pa\":%.4f,\"humidity_pct\":%.4f}",
               (double)data->temperature, (double)data->pressure, (double)data->humidity);
  if (len < 0 || (size_t)len >= sizeof(payload)) {
    ESP_LOGE(TAG, "Could not format MQTT measurements payload.");
    return -1;
  }
  return esp_mqtt_client_enqueue(mqtt_client, measurements_topic, payload, len, 1, 0, false);
}

bool reporting_is_acknowledged(int message_id) {
  return atomic_load(&acknowledged_id) == message_id;
}

esp_err_t reporting_stop(void) {
  return mqtt_started ? esp_mqtt_client_stop(mqtt_client) : ESP_OK;
}
#else
void report_sensor_data(const sensor_data_t *data) {
  char payload[32];
  const struct {
    const char *topic;
    float value;
  } reports[] = {
      {temperature_topic, data->temperature},
      {pressure_topic, data->pressure},
      {humidity_topic, data->humidity},
  };

  for (size_t i = 0; i < sizeof(reports) / sizeof(reports[0]); ++i) {
    format_value(reports[i].value, payload, sizeof(payload));
    if (esp_mqtt_client_publish(mqtt_client, reports[i].topic, payload, 0, 0, 0) < 0) {
      ESP_LOGE(TAG, "failed to publish %s", reports[i].topic);
    }
  }
}
#endif
