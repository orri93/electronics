#include "sdkconfig.h"

#if CONFIG_WORLDCLOCK_SERIAL_DEBUG

#include <inttypes.h>
#include "esp_log.h"
#include "serialdebug.h"
#include "version_info.h"

// ESP-IDF prefixes every line with the level and uptime in milliseconds.
static const char *TAG = "diag";

void serial_debug_initiate(void)
{
    ESP_LOGI(TAG, "World Clock serial debugging initialized.");
    ESP_LOGI(TAG, "Copyright 2026 Geirmundur Orri Sigurdsson");
    ESP_LOGI(TAG, "Firmware version %s, git %s, built %s", FIRMWARE_VERSION, FIRMWARE_GIT_REVISION,
             FIRMWARE_BUILD_TIME);
}

void serial_debug_startup_summary(bool rtc_available, bool wifi_configured, bool web_started)
{
    ESP_LOGI(TAG, "Features: RTC=%s, Wi-Fi=%s, Web=%s",
             rtc_available ? "enabled+detected" : "enabled+missing",
             wifi_configured ? "enabled" : "disabled",
             web_started ? "enabled" : "disabled");
}

void serial_debug_wifi_connect_attempt(unsigned attempt, int last_disconnect_reason)
{
    if (attempt <= 1) {
        ESP_LOGI(TAG, "Connecting to WiFi.");
    } else {
        ESP_LOGW(TAG, "WiFi retry #%u (last disconnect reason=%d).", attempt - 1, last_disconnect_reason);
    }
}

void serial_debug_wifi_connection_success(const esp_ip4_addr_t *ip, bool reestablished)
{
    ESP_LOGI(TAG, "WiFi %s, IP address: " IPSTR, reestablished ? "re-established" : "connected",
             IP2STR(ip));
}

void serial_debug_wifi_lost_connection(int reason)
{
    ESP_LOGW(TAG, "WiFi connection lost (reason=%d).", reason);
}

void serial_debug_sntp_initializing(const char *server1, const char *server2, uint32_t sync_interval_ms)
{
    if (server2) {
        ESP_LOGI(TAG, "Initializing SNTP with servers %s and %s, sync interval=%" PRIu32 " ms.",
                 server1, server2, sync_interval_ms);
    } else {
        ESP_LOGI(TAG, "Initializing SNTP with server %s, sync interval=%" PRIu32 " ms.",
                 server1, sync_interval_ms);
    }
}

void serial_debug_webinterface_started(uint16_t port)
{
    ESP_LOGI(TAG, "Web interface listening on port %u.", port);
}

void serial_debug_rtc_init_begin(const char *rtc_type)
{
    ESP_LOGI(TAG, "Initializing RTC (%s) over I2C.", rtc_type);
}

void serial_debug_rtc_probe_result(bool connected, bool running)
{
    ESP_LOGI(TAG, "RTC probe: connected=%s, oscillator_running=%s",
             connected ? "yes" : "no", running ? "yes" : "no");
}

void serial_debug_rtc_not_running(void)
{
    ESP_LOGW(TAG, "RTC oscillator stop flag set; time is invalid until the next synchronization.");
}

void serial_debug_rtc_epoch_read(time_t epoch)
{
    ESP_LOGI(TAG, "RTC epoch read at startup=%" PRId64, (int64_t)epoch);
}

void serial_debug_rtc_alarm_armed(int pin, time_t utc)
{
    struct tm t;
    if (gmtime_r(&utc, &t)) {
        ESP_LOGI(TAG, "RTC alarm armed (INT pin GPIO %d) for %02d:%02d UTC, epoch=%" PRId64,
                 pin, t.tm_hour, t.tm_min, (int64_t)utc);
    }
}

void serial_debug_time_synced(time_t epoch)
{
    ESP_LOGI(TAG, "Time synchronized from NTP, epoch=%" PRId64, (int64_t)epoch);
}

void serial_debug_mode_changed(const char *mode)
{
    ESP_LOGI(TAG, "Mode changed to: %s", mode);
}

void serial_debug_brightness_changed(int brightness)
{
    ESP_LOGI(TAG, "Brightness changed to: %d", brightness);
}

void serial_debug_alarm_changed(int hour, int minute)
{
    ESP_LOGI(TAG, "Alarm set to: %02d:%02d", hour, minute);
}

void serial_debug_alarm_enabled_changed(bool enabled)
{
    ESP_LOGI(TAG, "Alarm %s", enabled ? "enabled" : "disabled");
}

void serial_debug_alarm_sound_changed(int sound_id)
{
    ESP_LOGI(TAG, "Alarm sound changed to ID: %d", sound_id);
}

void serial_debug_alarm_triggered(int hour, int minute, int sound_id)
{
    ESP_LOGW(TAG, "Alarm triggered at %02d:%02d, sound ID=%d", hour, minute, sound_id);
}

#endif
