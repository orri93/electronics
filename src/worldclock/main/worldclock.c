#include <stdatomic.h>
#include <string.h>
#include <sys/time.h>
#include "esp_check.h"
#include "esp_event.h"
#include "esp_netif_sntp.h"
#include "esp_sntp.h"
#include "esp_timer.h"
#include "esp_wifi.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "sdkconfig.h"
#include "board.h"
#include "rtc.h"
#include "web.h"
#include "serialdebug.h"

enum { SHOW_TIME, SHOW_DATE, SET_HOUR, SET_MINUTE, SET_SOUND, SET_BRIGHTNESS, SET_ALARM_ENABLED,
       SHOW_IP, MODE_COUNT };
enum { SNTP_SYNC_INTERVAL_MS = 60000 };
static const char *TAG = "worldclock";
static portMUX_TYPE state_lock = portMUX_INITIALIZER_UNLOCKED;
static int settings[SETTING_COUNT] = {[ALARM_HOUR] = 7, [BRIGHTNESS] = 7, [ALARM_ENABLED] = 1};
static bool time_valid, ever_connected;
static atomic_bool synced, online;
static atomic_int last_disconnect_reason;
static esp_netif_t *station;

void worldclock_status(clock_status_t *status)
{
    *status = (clock_status_t){0};
    portENTER_CRITICAL(&state_lock);
    const bool valid = time_valid;
    memcpy(status->setting, settings, sizeof(settings));
    portEXIT_CRITICAL(&state_lock);
    status->available = valid && clock_times(time(NULL), status->zone);
}

void worldclock_set(clock_setting_t setting, int value, int minute)
{
    portENTER_CRITICAL(&state_lock);
    settings[setting] = value;
    if (setting == ALARM_HOUR) {
        settings[ALARM_MINUTE] = minute;
    }
    portEXIT_CRITICAL(&state_lock);
}

static void mark_time_valid(void)
{
    portENTER_CRITICAL(&state_lock);
    time_valid = true;
    portEXIT_CRITICAL(&state_lock);
}

static void sync_callback(struct timeval *tv)
{
    atomic_store(&synced, true);
}

static void network_event(void *arg, esp_event_base_t base, int32_t id, void *data)
{
    if (base == IP_EVENT && id == IP_EVENT_STA_GOT_IP) {
        const ip_event_got_ip_t *event = data;
        atomic_store(&online, true);
        ESP_LOGI(TAG, "Web interface: http://" IPSTR "/", IP2STR(&event->ip_info.ip));
        serial_debug_wifi_connection_success(&event->ip_info.ip, ever_connected);
        ever_connected = true;
    } else {
        const wifi_event_sta_disconnected_t *event = data;
        atomic_store(&last_disconnect_reason, event->reason);
        if (atomic_exchange(&online, false)) {
            serial_debug_wifi_lost_connection(event->reason);
        }
    }
}

static esp_err_t network_init(void)
{
    const char ssid[] = CONFIG_WORLDCLOCK_WIFI_SSID;
    const char password[] = CONFIG_WORLDCLOCK_WIFI_PASSWORD;
    wifi_config_t wifi = {0};
    if (sizeof(ssid) - 1 > sizeof(wifi.sta.ssid) || sizeof(password) - 1 > sizeof(wifi.sta.password)) {
        return ESP_ERR_INVALID_SIZE;
    }
    memcpy(wifi.sta.ssid, ssid, sizeof(ssid) - 1);
    memcpy(wifi.sta.password, password, sizeof(password) - 1);
    ESP_RETURN_ON_ERROR(esp_netif_init(), TAG, "initialize netif");
    ESP_RETURN_ON_ERROR(esp_event_loop_create_default(), TAG, "create event loop");
    station = esp_netif_create_default_wifi_sta();
    ESP_RETURN_ON_FALSE(station, ESP_ERR_NO_MEM, TAG, "create Wi-Fi station");
    wifi_init_config_t config = WIFI_INIT_CONFIG_DEFAULT();
    config.nvs_enable = 0;
    ESP_RETURN_ON_ERROR(esp_wifi_init(&config), TAG, "initialize Wi-Fi");
    ESP_RETURN_ON_ERROR(esp_wifi_set_storage(WIFI_STORAGE_RAM), TAG, "set Wi-Fi storage");
    ESP_RETURN_ON_ERROR(esp_wifi_set_mode(WIFI_MODE_STA), TAG, "set station mode");
    ESP_RETURN_ON_ERROR(esp_wifi_set_config(WIFI_IF_STA, &wifi), TAG, "configure station");
    ESP_RETURN_ON_ERROR(esp_event_handler_register(WIFI_EVENT, WIFI_EVENT_STA_DISCONNECTED, network_event, NULL),
                        TAG, "register disconnect handler");
    ESP_RETURN_ON_ERROR(esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, network_event, NULL),
                        TAG, "register IP handler");
    return esp_wifi_start();
}

static esp_err_t start_sntp(void)
{
#if CONFIG_LWIP_SNTP_MAX_SERVERS > 1
    esp_sntp_config_t config = ESP_NETIF_SNTP_DEFAULT_CONFIG_MULTIPLE(
        2, ESP_SNTP_SERVER_LIST("pool.ntp.org", "time.nist.gov"));
    serial_debug_sntp_initializing("pool.ntp.org", "time.nist.gov", SNTP_SYNC_INTERVAL_MS);
#else
    esp_sntp_config_t config = ESP_NETIF_SNTP_DEFAULT_CONFIG("pool.ntp.org");
    serial_debug_sntp_initializing("pool.ntp.org", NULL, SNTP_SYNC_INTERVAL_MS);
#endif
    config.wait_for_sync = false;
    config.sync_cb = sync_callback;
    esp_sntp_set_sync_interval(SNTP_SYNC_INTERVAL_MS);
    return esp_netif_sntp_init(&config);
}

static const char *mode_name(int mode)
{
    static const char *const names[] = {
        [SHOW_TIME] = "Show Hour Minutes", [SHOW_DATE] = "Show Date", [SET_HOUR] = "Set Alarm Hour",
        [SET_MINUTE] = "Set Alarm Minute", [SET_SOUND] = "Set Alarm Sound",
        [SET_BRIGHTNESS] = "Set Brightness", [SET_ALARM_ENABLED] = "Set Alarm On/Off",
        [SHOW_IP] = "Show WiFi Status",
    };
    return mode >= 0 && mode < MODE_COUNT ? names[mode] : "Unknown Mode";
}

static void report_setting_changes(const int *current, int *reported)
{
    if (current[BRIGHTNESS] != reported[BRIGHTNESS]) {
        serial_debug_brightness_changed(current[BRIGHTNESS]);
    }
    if (current[ALARM_HOUR] != reported[ALARM_HOUR] || current[ALARM_MINUTE] != reported[ALARM_MINUTE]) {
        serial_debug_alarm_changed(current[ALARM_HOUR], current[ALARM_MINUTE]);
    }
    if (current[ALARM_SOUND] != reported[ALARM_SOUND]) {
        serial_debug_alarm_sound_changed(current[ALARM_SOUND]);
    }
    if (current[ALARM_ENABLED] != reported[ALARM_ENABLED]) {
        serial_debug_alarm_enabled_changed(current[ALARM_ENABLED]);
    }
    memcpy(reported, current, sizeof(int) * SETTING_COUNT);
}

static void rotate_setting(int mode, int delta)
{
    if (!delta || mode < SET_HOUR || mode > SET_ALARM_ENABLED) {
        return;
    }
    const clock_setting_t setting = mode - SET_HOUR;
    static const int max[] = {[ALARM_HOUR] = 23, [ALARM_MINUTE] = 59,
                              [ALARM_SOUND] = SOUND_COUNT - 1, [BRIGHTNESS] = 7, [ALARM_ENABLED] = 1};
    portENTER_CRITICAL(&state_lock);
    const int value = settings[setting] + delta;
    settings[setting] = value < 0 ? 0 : value > max[setting] ? max[setting] : value;
    portEXIT_CRITICAL(&state_lock);
}

static void render(int mode, uint32_t ms, const clock_status_t *s)
{
    const int *setting = s->setting;
    int values[] = {DISPLAY_DASHES, DISPLAY_DASHES, DISPLAY_DASHES};
    int width = 1;
    bool colon = false;
    switch (mode) {
    case SHOW_TIME:
    case SHOW_DATE:
        if (s->available) {
            for (int i = 0; i < ZONE_COUNT; ++i) {
                const struct tm *t = &s->zone[i];
                values[i] = mode == SHOW_DATE ? (t->tm_mon + 1) * 100 + t->tm_mday :
                                                t->tm_hour * 100 + t->tm_min;
            }
            colon = mode == SHOW_DATE || ms / 1000 % 2 == 0;
            width = 4;
        }
        break;
    case SET_HOUR:
    case SET_MINUTE:
        values[0] = setting[ALARM_HOUR] * 100 + setting[ALARM_MINUTE];
        width = 4;
        colon = true;
        break;
    case SET_SOUND:
        values[0] = setting[ALARM_SOUND];
        break;
    case SET_BRIGHTNESS:
        values[0] = setting[BRIGHTNESS];
        width = 2;
        break;
    case SET_ALARM_ENABLED:
        values[0] = setting[ALARM_ENABLED] ? DISPLAY_ON : DISPLAY_OFF;
        break;
    case SHOW_IP: {
        esp_netif_ip_info_t info;
        values[0] = 6; // Disconnected, matching the Arduino WL_DISCONNECTED code.
        if (atomic_load(&online)) {
            const esp_err_t err = esp_netif_get_ip_info(station, &info);
            if (err == ESP_OK && info.ip.addr) {
                if (ms / 2000 % 2 == 0) {
                    values[0] = esp_ip4_addr1(&info.ip);
                    values[1] = esp_ip4_addr2(&info.ip);
                    values[2] = esp_ip4_addr3(&info.ip);
                } else {
                    values[0] = esp_ip4_addr4(&info.ip);
                }
            } else if (err != ESP_OK) {
                ESP_LOGW(TAG, "Read station IP: %s", esp_err_to_name(err));
            }
        }
        break;
    }
    }
    for (int i = 0; i < ZONE_COUNT; ++i) {
        board_display(i, values[i], width, colon, setting[BRIGHTNESS]);
    }
}

void app_main(void)
{
    board_init();
    serial_debug_initiate();

    serial_debug_rtc_init_begin("DS3232");
    const esp_err_t rtc_error = ds3232_init();
    const bool rtc_present = rtc_error == ESP_OK;
    bool rtc_valid = false;
    bool rtc_alarm_ok = false, rtc_alarm_fault = false;
    if (rtc_present) {
        time_t utc;
        const esp_err_t err = ds3232_read(&utc);
        if (err == ESP_OK && settimeofday(&(struct timeval){.tv_sec = utc}, NULL) == 0) {
            mark_time_valid();
            rtc_valid = true;
            serial_debug_rtc_epoch_read(utc);
        } else {
            ESP_LOGW(TAG, "RTC could not seed the clock: %s", err == ESP_OK ?
                     "settimeofday failed" : esp_err_to_name(err));
        }
    } else {
        ESP_LOGW(TAG, "RTC unavailable: %s", esp_err_to_name(rtc_error));
    }

    const esp_err_t wifi = CONFIG_WORLDCLOCK_WIFI_SSID[0] ? network_init() : ESP_ERR_NOT_SUPPORTED;
    bool web_started = false;
    if (wifi == ESP_OK) {
        const esp_err_t err = web_start();
        web_started = err == ESP_OK;
        if (err != ESP_OK) {
            ESP_LOGE(TAG, "HTTP server: %s", esp_err_to_name(err));
        }
    } else {
        ESP_LOGW(TAG, "Offline mode: %s", CONFIG_WORLDCLOCK_WIFI_SSID[0] ?
                 esp_err_to_name(wifi) : "Wi-Fi SSID not configured");
    }
    serial_debug_startup_summary(rtc_present, wifi == ESP_OK, web_started);

    int mode = SHOW_TIME, last_alarm_day = -1, last_alarm_setting = -1;
    int armed_hour = -1, armed_minute = -1;
    unsigned wifi_attempts = 0;
    int reported_setting[SETTING_COUNT];
    {
        clock_status_t initial;
        worldclock_status(&initial);
        memcpy(reported_setting, initial.setting, sizeof(reported_setting));
    }
    time_t alarm_utc = -1;
    bool alarm_was_enabled = true;
    uint32_t last_alarm_disable = 0;
    bool button_raw = false, button_stable = false, attempted = false;
    bool sntp_started = false, sntp_attempted = false;
    uint32_t button_changed = 0, last_wifi = 0, last_sntp = 0, last_display = 0, last_alarm_check = 0;
    for (;;) {
        const uint32_t ms = esp_timer_get_time() / 1000;
        const bool pressed = board_button_pressed();
        int delta = board_encoder_delta();
        if (pressed != button_raw) {
            button_raw = pressed;
            button_changed = ms;
        }
        if (button_stable != button_raw && ms - button_changed >= 25) {
            button_stable = button_raw;
            if (button_stable) {
                board_audio_stop();
                mode = (mode + 1) % MODE_COUNT;
                delta = 0;
                serial_debug_mode_changed(mode_name(mode));
            }
        }
        rotate_setting(mode, delta);

        const bool connected = atomic_load(&online);
        if (connected) {
            wifi_attempts = 0;
        }
        if (wifi == ESP_OK && !connected && (!attempted || ms - last_wifi >= 5000)) {
            attempted = true;
            last_wifi = ms;
            serial_debug_wifi_connect_attempt(++wifi_attempts, atomic_load(&last_disconnect_reason));
            const esp_err_t err = esp_wifi_connect();
            if (err != ESP_OK) {
                ESP_LOGW(TAG, "Wi-Fi connect: %s", esp_err_to_name(err));
            }
        }
        if (connected && !sntp_started && (!sntp_attempted || ms - last_sntp >= 5000)) {
            sntp_attempted = true;
            last_sntp = ms;
            const esp_err_t err = start_sntp();
            sntp_started = err == ESP_OK;
            if (!sntp_started) {
                ESP_LOGW(TAG, "SNTP startup: %s", esp_err_to_name(err));
            }
        }
        const bool updated = atomic_exchange(&synced, false);
        if (updated) {
            mark_time_valid();
            serial_debug_time_synced(time(NULL));
            if (rtc_present) {
                const esp_err_t err = ds3232_write(time(NULL));
                rtc_valid = err == ESP_OK;
                if (!rtc_valid) {
                    rtc_alarm_ok = false;
                    ESP_LOGW(TAG, "RTC update: %s", esp_err_to_name(err));
                }
            }
        }

        clock_status_t s;
        worldclock_status(&s);
        report_setting_changes(s.setting, reported_setting);
        const bool alarm_enabled = s.setting[ALARM_ENABLED];
        const bool alarm_enabled_changed = alarm_enabled != alarm_was_enabled;
        alarm_was_enabled = alarm_enabled;
        if (!alarm_enabled) {
            if (alarm_enabled_changed) {
                board_audio_stop();
                rtc_alarm_ok = false;
                armed_hour = -1;
            }
            if (rtc_present && (alarm_enabled_changed ||
                                (rtc_alarm_fault && ms - last_alarm_disable >= 60000))) {
                last_alarm_disable = ms;
                const esp_err_t err = ds3232_disable_alarm();
                rtc_alarm_fault = err != ESP_OK;
                if (rtc_alarm_fault) {
                    ESP_LOGW(TAG, "Disarm RTC alarm: %s (software alarm is off)", esp_err_to_name(err));
                }
            }
        } else {
            board_audio_update(ms, s.setting[ALARM_SOUND]);
        }
        const bool irq = alarm_enabled && rtc_alarm_ok && ds3232_alarm_pending();
        if (alarm_enabled && (alarm_enabled_changed || irq || updated || ms - last_alarm_check >= 200)) {
            last_alarm_check = ms;
            const struct tm *local = &s.zone[HOUSTON];
            const int day = local->tm_year * 366 + local->tm_yday;
            const int hour = s.setting[ALARM_HOUR], minute = s.setting[ALARM_MINUTE];
            const int alarm_setting = hour * 60 + minute;
            const int fired_day = alarm_setting == last_alarm_setting ? last_alarm_day : -1;
            const bool triggered = s.available && local->tm_hour == hour &&
                                   local->tm_min == minute && day != fired_day;
            if (triggered) {
                last_alarm_day = day;
                last_alarm_setting = alarm_setting;
                board_audio_start(ms);
                serial_debug_alarm_triggered(hour, minute, s.setting[ALARM_SOUND]);
            }
            const time_t utc = time(NULL);
            if (rtc_valid && s.available && (updated || irq || triggered || utc >= alarm_utc ||
                                             hour != armed_hour || minute != armed_minute)) {
                const time_t next = clock_next_alarm(utc, hour, minute, triggered ? day : fired_day);
                const esp_err_t err = ds3232_set_alarm(next);
                rtc_alarm_ok = err == ESP_OK;
                rtc_alarm_fault = !rtc_alarm_ok;
                if (!rtc_alarm_ok) {
                    ESP_LOGW(TAG, "RTC alarm: %s (software alarm remains active)", esp_err_to_name(err));
                }
                alarm_utc = rtc_alarm_ok ? next : utc + 60;
                armed_hour = hour;
                armed_minute = minute;
            }
        }
        if (ms - last_display >= 100) {
            last_display = ms;
            render(mode, ms, &s);
            board_led(ms, connected, attempted && ms - last_wifi < 1600,
                      !rtc_valid || rtc_alarm_fault);
        }
        vTaskDelay(pdMS_TO_TICKS(10) ? pdMS_TO_TICKS(10) : 1);
    }
}
