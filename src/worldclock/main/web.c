#include <stdio.h>
#include <stdlib.h>
#include "esp_http_server.h"
#include "esp_log.h"
#include "board.h"
#include "web.h"
#include "serialdebug.h"

extern const char index_html_start[] asm("_binary_index_html_start");

static esp_err_t root(httpd_req_t *req)
{
    httpd_resp_set_type(req, "text/html");
    return httpd_resp_sendstr(req, index_html_start);
}

static esp_err_t status_get(httpd_req_t *req)
{
    clock_status_t s;
    worldclock_status(&s);
    const char *available = s.available ? "true" : "false";
    char json[360];
    int n = snprintf(json, sizeof(json),
        "{\"houston\":{\"hour\":%d,\"minute\":%d,\"available\":%s},"
        "\"bangkok\":{\"hour\":%d,\"minute\":%d,\"available\":%s},"
        "\"iceland\":{\"hour\":%d,\"minute\":%d,\"available\":%s},"
        "\"alarm\":{\"hour\":%d,\"minute\":%d,\"sound\":%d,\"soundCount\":%d,\"enabled\":%s},"
        "\"brightness\":%d}",
        s.zone[HOUSTON].tm_hour, s.zone[HOUSTON].tm_min, available,
        s.zone[BANGKOK].tm_hour, s.zone[BANGKOK].tm_min, available,
        s.zone[ICELAND].tm_hour, s.zone[ICELAND].tm_min, available,
        s.setting[ALARM_HOUR], s.setting[ALARM_MINUTE], s.setting[ALARM_SOUND],
        SOUND_COUNT, s.setting[ALARM_ENABLED] ? "true" : "false", s.setting[BRIGHTNESS]);
    if (n < 0 || n >= sizeof(json)) {
        return httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Status unavailable");
    }
    httpd_resp_set_type(req, "application/json");
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");
    return httpd_resp_send(req, json, n);
}

static bool form_number(const char *form, const char *key, int max, int *out)
{
    char value[8];
    if (httpd_query_key_value(form, key, value, sizeof(value)) != ESP_OK ||
        value[0] < '0' || value[0] > '9') {
        return false;
    }
    char *end;
    const long number = strtol(value, &end, 10);
    if (*end || number > max) {
        return false;
    }
    *out = number;
    return true;
}

static esp_err_t setting_post(httpd_req_t *req)
{
    char form[64];
    if (!req->content_len || req->content_len >= sizeof(form)) {
        return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Invalid form length");
    }
    size_t read = 0;
    while (read < req->content_len) {
        int n = httpd_req_recv(req, form + read, req->content_len - read);
        if (n <= 0) {
            if (n == HTTPD_SOCK_ERR_TIMEOUT) {
                return httpd_resp_send_err(req, HTTPD_408_REQ_TIMEOUT, "Form read timed out");
            }
            ESP_LOGW("web", "Form read failed: %d", n);
            return ESP_FAIL;
        }
        read += n;
    }
    form[read] = '\0';
    const clock_setting_t setting = *(const clock_setting_t *)req->user_ctx;
    int value, minute = 0;
    const int max = setting == ALARM_ENABLED ? 1 : setting == BRIGHTNESS ? 7 : SOUND_COUNT - 1;
    const bool valid = setting == ALARM_HOUR ?
        form_number(form, "hour", 23, &value) && form_number(form, "minute", 59, &minute) :
        form_number(form, "value", max, &value);
    if (!valid) {
        return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Invalid setting");
    }
    if (worldclock_set(setting, value, minute) != ESP_OK) {
        return httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "Could not save setting to flash");
    }
    httpd_resp_set_status(req, "204 No Content");
    return httpd_resp_send(req, NULL, 0);
}

esp_err_t web_start(void)
{
    static clock_setting_t alarm = ALARM_HOUR, brightness = BRIGHTNESS, sound = ALARM_SOUND;
    static clock_setting_t enabled = ALARM_ENABLED;
    const httpd_uri_t routes[] = {
        {.uri = "/", .method = HTTP_GET, .handler = root},
        {.uri = "/status", .method = HTTP_GET, .handler = status_get},
        {.uri = "/set/alarm", .method = HTTP_POST, .handler = setting_post, .user_ctx = &alarm},
        {.uri = "/set/alarm-enabled", .method = HTTP_POST, .handler = setting_post, .user_ctx = &enabled},
        {.uri = "/set/brightness", .method = HTTP_POST, .handler = setting_post, .user_ctx = &brightness},
        {.uri = "/set/alarm-sound", .method = HTTP_POST, .handler = setting_post, .user_ctx = &sound},
    };
    const httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    httpd_handle_t server;
    esp_err_t err = httpd_start(&server, &config);
    if (err != ESP_OK) {
        return err;
    }
    for (size_t i = 0; i < sizeof(routes) / sizeof(routes[0]); ++i) {
        err = httpd_register_uri_handler(server, &routes[i]);
        if (err != ESP_OK) {
            ESP_ERROR_CHECK_WITHOUT_ABORT(httpd_stop(server));
            return err;
        }
    }
    serial_debug_webinterface_started(config.server_port);
    return ESP_OK;
}
