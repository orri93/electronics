#include <stdatomic.h>
#include <stdint.h>
#include <string.h>

#include "esp_check.h"
#include "esp_event.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_timer.h"
#include "esp_wifi.h"

#include "sdkconfig.h"
#include "serialdebug.h"
#include "wifi.h"

enum { WIFI_RETRY_INTERVAL_US = 5000000 };

static const char *TAG = "wifi";
static atomic_bool connected;
static atomic_int last_disconnect_reason;
static atomic_int_fast64_t retry_at_us;
static atomic_uint_least32_t station_ip_addr;
static esp_netif_t *station;
static bool configured;
#if CONFIG_IAM_DEEP_SLEEP
static bool started;
#endif
static bool ever_connected;
static unsigned connect_attempt;

static void network_event(void *arg, esp_event_base_t base, int32_t id, void *data) {
  (void)arg;
  if (base == IP_EVENT && id == IP_EVENT_STA_GOT_IP) {
    const ip_event_got_ip_t *event = data;
    atomic_store(&station_ip_addr, event->ip_info.ip.addr);
    atomic_store(&connected, true);
    atomic_store(&retry_at_us, 0);
    const esp_ip4_addr_t ip = event->ip_info.ip;
    serial_debug_wifi_connection_success(&ip, ever_connected);
    ever_connected = true;
  } else if (base == WIFI_EVENT && id == WIFI_EVENT_STA_DISCONNECTED) {
    const wifi_event_sta_disconnected_t *event = data;
    atomic_store(&last_disconnect_reason, event->reason);
    if (atomic_exchange(&connected, false)) {
      serial_debug_wifi_lost_connection(event->reason);
    }
    atomic_store(&retry_at_us, esp_timer_get_time() + WIFI_RETRY_INTERVAL_US);
  }
}

esp_err_t wifi_init(void) {
  ESP_RETURN_ON_ERROR(esp_netif_init(), TAG, "initialize netif");
  ESP_RETURN_ON_ERROR(esp_event_loop_create_default(), TAG, "create event loop");

  const char ssid[] = CONFIG_IAM_WIFI_SSID;
  const char password[] = CONFIG_IAM_WIFI_PASSWORD;
  if (ssid[0] == '\0') {
    if (password[0] != '\0') {
      ESP_LOGE(TAG, "Wi-Fi password is set but SSID is empty.");
      return ESP_ERR_INVALID_ARG;
    }
    ESP_LOGW(TAG, "Wi-Fi is not configured; operating offline.");
    return ESP_OK;
  }
  if (sizeof(ssid) - 1 > sizeof(((wifi_config_t *)0)->sta.ssid) ||
      sizeof(password) - 1 > sizeof(((wifi_config_t *)0)->sta.password)) {
    ESP_LOGE(TAG, "Wi-Fi SSID or password exceeds the ESP-IDF limit.");
    return ESP_ERR_INVALID_SIZE;
  }

  wifi_config_t wifi = {0};
  memcpy(wifi.sta.ssid, ssid, sizeof(ssid) - 1);
  memcpy(wifi.sta.password, password, sizeof(password) - 1);
  wifi.sta.threshold.authmode = WIFI_AUTH_OPEN;
  wifi.sta.pmf_cfg.capable = true;
  wifi.sta.pmf_cfg.required = false;

  station = esp_netif_create_default_wifi_sta();
  ESP_RETURN_ON_FALSE(station != NULL, ESP_ERR_NO_MEM, TAG, "create station interface");

  wifi_init_config_t init_config = WIFI_INIT_CONFIG_DEFAULT();
  init_config.nvs_enable = 0;
  ESP_RETURN_ON_ERROR(esp_wifi_init(&init_config), TAG, "initialize Wi-Fi");
  ESP_RETURN_ON_ERROR(esp_wifi_set_storage(WIFI_STORAGE_RAM), TAG, "set Wi-Fi storage");
  ESP_RETURN_ON_ERROR(esp_wifi_set_mode(WIFI_MODE_STA), TAG, "set station mode");
  ESP_RETURN_ON_ERROR(esp_wifi_set_config(WIFI_IF_STA, &wifi), TAG, "configure station");
  ESP_RETURN_ON_ERROR(
      esp_event_handler_register(WIFI_EVENT, WIFI_EVENT_STA_DISCONNECTED, network_event, NULL), TAG,
      "register disconnect handler");
  ESP_RETURN_ON_ERROR(
      esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, network_event, NULL), TAG,
      "register IP handler");
  ESP_RETURN_ON_ERROR(esp_wifi_start(), TAG, "start Wi-Fi");
#if CONFIG_IAM_DEEP_SLEEP
  started = true;
#endif
  ESP_RETURN_ON_ERROR(esp_wifi_set_ps(WIFI_PS_NONE), TAG, "disable Wi-Fi power save");

  configured = true;
  connect_attempt = 1;
  serial_debug_wifi_connecting(connect_attempt);
  atomic_store(&retry_at_us, esp_timer_get_time() + WIFI_RETRY_INTERVAL_US);
  const esp_err_t err = esp_wifi_connect();
  if (err != ESP_OK) {
    ESP_LOGE(TAG, "start Wi-Fi connection: %s", esp_err_to_name(err));
    atomic_store(&retry_at_us, esp_timer_get_time() + WIFI_RETRY_INTERVAL_US);
  }
  return ESP_OK;
}

#if CONFIG_IAM_DEEP_SLEEP
esp_err_t wifi_stop(void) {
  return started ? esp_wifi_stop() : ESP_OK;
}
#endif

void wifi_retry_if_due(void) {
  if (!configured || atomic_load(&connected)) {
    return;
  }

  const int64_t retry_at = atomic_load(&retry_at_us);
  const int64_t now = esp_timer_get_time();
  if (retry_at != 0 && now < retry_at) {
    return;
  }

  ++connect_attempt;
  serial_debug_wifi_connecting(connect_attempt);
  const esp_err_t err = esp_wifi_connect();
  atomic_store(&retry_at_us, now + WIFI_RETRY_INTERVAL_US);
  if (err != ESP_OK) {
    ESP_LOGW(TAG, "Wi-Fi reconnect request failed: %s (previous reason=%d)", esp_err_to_name(err),
             atomic_load(&last_disconnect_reason));
  }
}

bool wifi_is_configured(void) {
  return configured;
}

bool wifi_is_connected(void) {
  return atomic_load(&connected);
}

esp_ip4_addr_t wifi_ip(void) {
  return (esp_ip4_addr_t){.addr = atomic_load(&station_ip_addr)};
}
