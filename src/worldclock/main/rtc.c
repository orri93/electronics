#include <stdbool.h>
#include <stdint.h>
#include "driver/gpio.h"
#include "driver/i2c_master.h"
#include "esp_check.h"
#include "rtc.h"
#include "serialdebug.h"

enum { CONTROL = 0x0e, STATUS = 0x0f, ALARM1 = 0x07, RTC_INTERRUPT = GPIO_NUM_27 };
static const char *TAG = "rtc";
static i2c_master_dev_handle_t rtc;

static esp_err_t read_regs(uint8_t reg, uint8_t *out, size_t size)
{
    return i2c_master_transmit_receive(rtc, &reg, 1, out, size, 50);
}

static esp_err_t write_reg(uint8_t reg, uint8_t value)
{
    const uint8_t data[] = {reg, value};
    return i2c_master_transmit(rtc, data, sizeof(data), 50);
}

static int decimal(uint8_t bcd)
{
    return (bcd & 0x0f) <= 9 ? (bcd >> 4) * 10 + (bcd & 0x0f) : -1;
}

static uint8_t bcd(int value)
{
    return ((value / 10) << 4) | (value % 10);
}

esp_err_t ds3232_init(void)
{
    const gpio_config_t irq = {
        .pin_bit_mask = 1ULL << RTC_INTERRUPT, .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
    };
    ESP_RETURN_ON_ERROR(gpio_config(&irq), TAG, "configure INT/SQW");
    const i2c_master_bus_config_t bus_config = {
        .i2c_port = I2C_NUM_0, .sda_io_num = GPIO_NUM_21, .scl_io_num = GPIO_NUM_22,
        .clk_source = I2C_CLK_SRC_DEFAULT, .glitch_ignore_cnt = 7,
    };
    i2c_master_bus_handle_t bus;
    ESP_RETURN_ON_ERROR(i2c_new_master_bus(&bus_config, &bus), TAG, "create RTC bus");
    const i2c_device_config_t dev = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7, .device_address = 0x68, .scl_speed_hz = 100000,
    };
    ESP_RETURN_ON_ERROR(i2c_master_bus_add_device(bus, &dev, &rtc), TAG, "add DS3232");
    uint8_t ctrl, status = 0;
    const esp_err_t probe = read_regs(CONTROL, &ctrl, 1);
    const bool status_ok = probe == ESP_OK && read_regs(STATUS, &status, 1) == ESP_OK;
    serial_debug_rtc_probe_result(probe == ESP_OK, status_ok && !(status & 0x80));
    if (status_ok && (status & 0x80)) {
        serial_debug_rtc_not_running();
    }
    ESP_RETURN_ON_ERROR(probe, TAG, "probe DS3232");
    // Enable the oscillator and select interrupt mode, with both alarms initially off.
    return write_reg(CONTROL, (ctrl & ~0x83) | 0x04);
}

esp_err_t ds3232_read(time_t *utc)
{
    uint8_t status, raw[7];
    ESP_RETURN_ON_ERROR(read_regs(STATUS, &status, 1), TAG, "read RTC status");
    if (status & 0x80) {
        return ESP_ERR_INVALID_STATE; // Oscillator stopped: UTC is not trustworthy.
    }
    ESP_RETURN_ON_ERROR(read_regs(0, raw, sizeof(raw)), TAG, "read RTC time");
    int hour = decimal(raw[2] & 0x3f);
    if (raw[2] & 0x40) {
        const int hour12 = decimal(raw[2] & 0x1f);
        hour = hour12 >= 1 && hour12 <= 12 ? hour12 % 12 + ((raw[2] & 0x20) ? 12 : 0) : -1;
    }
    const int year = decimal(raw[6]), month = decimal(raw[5] & 0x1f);
    const int day = decimal(raw[4] & 0x3f), minute = decimal(raw[1]), second = decimal(raw[0]);
    if ((raw[5] & 0x80) || year < 0 || year > 99 || month < 1 || month > 12 ||
        day < 1 || day > 31 || hour < 0 || hour > 23 ||
        minute < 0 || minute > 59 || second < 0 || second > 59) {
        return ESP_ERR_INVALID_RESPONSE;
    }
    static const int month_days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (day > month_days[month - 1] + (month == 2 && year % 4 == 0)) {
        return ESP_ERR_INVALID_RESPONSE;
    }
    // Decode the calendar as UTC, independently of the C library's time zone.
    int days = 10957 + year * 365 + (year + 3) / 4 + day - 1; // 2000-01-01 from Unix epoch.
    for (int m = 1; m < month; ++m) {
        days += month_days[m - 1] + (m == 2 && year % 4 == 0);
    }
    *utc = (time_t)days * 86400 + hour * 3600 + minute * 60 + second;
    return ESP_OK;
}

esp_err_t ds3232_write(time_t utc)
{
    struct tm t;
    if (!gmtime_r(&utc, &t) || t.tm_year < 100 || t.tm_year > 199) {
        return ESP_ERR_INVALID_ARG;
    }
    const uint8_t data[] = {
        0, bcd(t.tm_sec), bcd(t.tm_min), bcd(t.tm_hour), t.tm_wday + 1,
        bcd(t.tm_mday), bcd(t.tm_mon + 1), bcd(t.tm_year - 100),
    };
    ESP_RETURN_ON_ERROR(i2c_master_transmit(rtc, data, sizeof(data), 50), TAG, "write UTC");
    uint8_t status;
    ESP_RETURN_ON_ERROR(read_regs(STATUS, &status, 1), TAG, "read RTC status");
    return write_reg(STATUS, (status & ~0x80) | 0x03); // Leave alarm flags unchanged.
}

static esp_err_t disable_alarm(uint8_t *ctrl)
{
    uint8_t status;
    ESP_RETURN_ON_ERROR(read_regs(CONTROL, ctrl, 1), TAG, "read RTC control");
    ESP_RETURN_ON_ERROR(write_reg(CONTROL, *ctrl & ~0x01), TAG, "disable alarm");
    ESP_RETURN_ON_ERROR(read_regs(STATUS, &status, 1), TAG, "read alarm status");
    return write_reg(STATUS, (status & ~0x01) | 0x02);
}

esp_err_t ds3232_disable_alarm(void)
{
    uint8_t ctrl;
    return disable_alarm(&ctrl);
}

esp_err_t ds3232_set_alarm(time_t utc)
{
    struct tm t;
    if (utc < 0 || !gmtime_r(&utc, &t)) {
        return ESP_ERR_INVALID_ARG;
    }
    uint8_t ctrl;
    ESP_RETURN_ON_ERROR(disable_alarm(&ctrl), TAG, "disarm previous alarm");
    const uint8_t data[] = {ALARM1, bcd(t.tm_sec), bcd(t.tm_min), bcd(t.tm_hour), bcd(t.tm_mday)};
    ESP_RETURN_ON_ERROR(i2c_master_transmit(rtc, data, sizeof(data), 50), TAG, "write UTC alarm");
    ESP_RETURN_ON_ERROR(write_reg(CONTROL, ctrl | 0x01), TAG, "enable alarm");
    serial_debug_rtc_alarm_armed(RTC_INTERRUPT, utc);
    return ESP_OK;
}

bool ds3232_alarm_pending(void)
{
    return gpio_get_level(RTC_INTERRUPT) == 0;
}
