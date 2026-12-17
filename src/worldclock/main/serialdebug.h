#pragma once

#include <stdbool.h>
#include <stdint.h>
#include <time.h>
#include "esp_netif_ip_addr.h"
#include "sdkconfig.h"

#if CONFIG_WORLDCLOCK_SERIAL_DEBUG

void serial_debug_initiate(void);
void serial_debug_startup_summary(bool rtc_available, bool wifi_configured, bool web_started);
void serial_debug_wifi_connect_attempt(unsigned attempt, int last_disconnect_reason);
void serial_debug_wifi_connection_success(const esp_ip4_addr_t *ip, bool reestablished);
void serial_debug_wifi_lost_connection(int reason);
void serial_debug_sntp_initializing(const char *server1, const char *server2,
                                    uint32_t sync_interval_ms);
void serial_debug_webinterface_started(uint16_t port);

void serial_debug_rtc_init_begin(const char *rtc_type);
void serial_debug_rtc_probe_result(bool connected, bool running);
void serial_debug_rtc_not_running(void);
void serial_debug_rtc_epoch_read(time_t epoch);

void serial_debug_time_synced(time_t epoch);

void serial_debug_mode_changed(const char *mode);
void serial_debug_brightness_changed(int brightness);
void serial_debug_alarm_changed(int hour, int minute);
void serial_debug_alarm_enabled_changed(bool enabled);
void serial_debug_alarm_sound_changed(int sound_id);
void serial_debug_alarm_triggered(int hour, int minute, int sound_id);

#else

static inline void serial_debug_initiate(void) {
}
static inline void serial_debug_startup_summary(bool rtc_available, bool wifi_configured,
                                                bool web_started) {
}
static inline void serial_debug_wifi_connect_attempt(unsigned attempt, int last_disconnect_reason) {
}
static inline void serial_debug_wifi_connection_success(const esp_ip4_addr_t *ip,
                                                        bool reestablished) {
}
static inline void serial_debug_wifi_lost_connection(int reason) {
}
static inline void serial_debug_sntp_initializing(const char *server1, const char *server2,
                                                  uint32_t sync_interval_ms) {
}
static inline void serial_debug_webinterface_started(uint16_t port) {
}

static inline void serial_debug_rtc_init_begin(const char *rtc_type) {
}
static inline void serial_debug_rtc_probe_result(bool connected, bool running) {
}
static inline void serial_debug_rtc_not_running(void) {
}
static inline void serial_debug_rtc_epoch_read(time_t epoch) {
}

static inline void serial_debug_time_synced(time_t epoch) {
}

static inline void serial_debug_mode_changed(const char *mode) {
}
static inline void serial_debug_brightness_changed(int brightness) {
}
static inline void serial_debug_alarm_changed(int hour, int minute) {
}
static inline void serial_debug_alarm_enabled_changed(bool enabled) {
}
static inline void serial_debug_alarm_sound_changed(int sound_id) {
}
static inline void serial_debug_alarm_triggered(int hour, int minute, int sound_id) {
}

#endif
