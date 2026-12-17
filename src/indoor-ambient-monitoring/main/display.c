#include <stdio.h>
#include <string.h>

#include "driver/gpio.h"
#include "driver/spi_master.h"
#include "esp_check.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "convert.h"
#include "display.h"
#include "format.h"
#include "sdkconfig.h"
#include "fonts.h"

enum {
  DISPLAY_WIDTH = 102,
  DISPLAY_PAGES = 8,
  DISPLAY_PIN_SI = 13,
  DISPLAY_PIN_SCK = 14,
  DISPLAY_PIN_CS = 15,
  DISPLAY_PIN_A0 = 16,
  DISPLAY_PIN_RESET = 17,
};

static const char *TAG = "display";
static spi_device_handle_t display_spi;

static esp_err_t write_bytes(bool data_mode, const uint8_t *bytes, size_t length) {
  ESP_RETURN_ON_ERROR(gpio_set_level(DISPLAY_PIN_A0, data_mode), TAG, "set command/data pin");
  spi_transaction_t transaction = {
      .length = length * 8,
      .tx_buffer = bytes,
  };
  return spi_device_polling_transmit(display_spi, &transaction);
}

static esp_err_t write_command(uint8_t command) {
  return write_bytes(false, &command, 1);
}

static esp_err_t write_data(const uint8_t *data, size_t length) {
  return write_bytes(true, data, length);
}

static esp_err_t set_address(uint8_t column, uint8_t page) {
  ESP_RETURN_ON_ERROR(write_command((uint8_t)(0x10 | ((column >> 4) & 0x0F))), TAG,
                      "set high column");
  ESP_RETURN_ON_ERROR(write_command((uint8_t)(column & 0x0F)), TAG, "set low column");
  return write_command((uint8_t)(0xB0 | (page & 0x0F)));
}

static esp_err_t clear_display(void) {
  const uint8_t blank[DISPLAY_WIDTH] = {0};
  for (uint8_t page = 0; page < DISPLAY_PAGES; ++page) {
    ESP_RETURN_ON_ERROR(set_address(0, page), TAG, "set clear position");
    ESP_RETURN_ON_ERROR(write_data(blank, sizeof(blank)), TAG, "clear display page");
  }
  return ESP_OK;
}

static esp_err_t write_string(uint8_t column, uint8_t page, const uint8_t *font, const char *text) {
  if (font[0] != 'F' || font[1] != 'V' || font[4] == 0 || font[6] == 0 || font[7] == 0) {
    return ESP_ERR_INVALID_ARG;
  }

  const uint8_t width = font[4];
  const uint8_t pages = font[6];
  const uint8_t first_char = font[2];
  const uint8_t last_char = font[3];
  const uint8_t bytes_per_glyph = font[7];
  if (page + pages > DISPLAY_PAGES) {
    return ESP_ERR_INVALID_SIZE;
  }

  for (uint8_t glyph_page = 0; glyph_page < pages; ++glyph_page) {
    uint8_t row[DISPLAY_WIDTH] = {0};
    uint8_t row_length = 0;
    uint8_t text_column = column;
    for (const unsigned char *character = (const unsigned char *)text;
         *character != '\0' && text_column < DISPLAY_WIDTH; ++character) {
      if (*character < first_char || *character > last_char) {
        continue;
      }
      const size_t glyph_offset = 8 + (size_t)(*character - first_char) * bytes_per_glyph;
      const uint8_t glyph_length =
          text_column + width > DISPLAY_WIDTH ? DISPLAY_WIDTH - text_column : width;
      memcpy(row + row_length, font + glyph_offset + (size_t)glyph_page * width, glyph_length);
      row_length += glyph_length;
      text_column += width;
    }
    if (row_length != 0) {
      ESP_RETURN_ON_ERROR(set_address(column, page + glyph_page), TAG, "set text position");
      ESP_RETURN_ON_ERROR(write_data(row, row_length), TAG, "write text row");
    }
  }
  return ESP_OK;
}

static esp_err_t set_contrast(uint8_t contrast) {
  ESP_RETURN_ON_ERROR(write_command(0x81), TAG, "select electronic volume");
  return write_command(contrast & 0x3F);
}

esp_err_t display_init(void) {
  const gpio_config_t gpio_config_data = {
      .pin_bit_mask = (1ULL << DISPLAY_PIN_A0) | (1ULL << DISPLAY_PIN_RESET),
      .mode = GPIO_MODE_OUTPUT,
      .pull_up_en = GPIO_PULLUP_DISABLE,
      .pull_down_en = GPIO_PULLDOWN_DISABLE,
      .intr_type = GPIO_INTR_DISABLE,
  };
  ESP_RETURN_ON_ERROR(gpio_config(&gpio_config_data), TAG, "configure display GPIO");

  const spi_bus_config_t bus_config = {
      .mosi_io_num = DISPLAY_PIN_SI,
      .miso_io_num = -1,
      .sclk_io_num = DISPLAY_PIN_SCK,
      .quadwp_io_num = -1,
      .quadhd_io_num = -1,
      .max_transfer_sz = DISPLAY_WIDTH,
  };
  ESP_RETURN_ON_ERROR(spi_bus_initialize(SPI2_HOST, &bus_config, SPI_DMA_CH_AUTO), TAG,
                      "initialize display SPI bus");

  const spi_device_interface_config_t device_config = {
      .clock_speed_hz = 1000000,
      .mode = 3,
      .spics_io_num = DISPLAY_PIN_CS,
      .queue_size = 1,
  };
  ESP_RETURN_ON_ERROR(spi_bus_add_device(SPI2_HOST, &device_config, &display_spi), TAG,
                      "add display SPI device");
  ESP_RETURN_ON_ERROR(gpio_set_level(DISPLAY_PIN_RESET, 0), TAG, "assert display reset");
  vTaskDelay(pdMS_TO_TICKS(10));
  ESP_RETURN_ON_ERROR(gpio_set_level(DISPLAY_PIN_RESET, 1), TAG, "release display reset");
  vTaskDelay(pdMS_TO_TICKS(10));

  const uint8_t init_sequence[] = {
      0x40, 0xA1, 0xC0, 0xA4, 0xA6, 0xA2, 0x2F, 0x27, 0x81, 0x10, 0xFA, 0x90, 0xAF,
  };
  ESP_RETURN_ON_ERROR(write_bytes(false, init_sequence, sizeof(init_sequence)), TAG,
                      "initialize DOGS102");
  ESP_RETURN_ON_ERROR(set_contrast(CONFIG_IAM_DISPLAY_CONTRAST), TAG, "set contrast");
  return clear_display();
}

void display_sensor_failure(uint8_t sensor_id) {
  char text[32];
  snprintf(text, sizeof(text), "Sensor failure %02x", sensor_id);
  ESP_ERROR_CHECK(clear_display());
  ESP_ERROR_CHECK(write_string(0, 0, font_6x8, text));
}

void display_wifi_connecting(void) {
  ESP_ERROR_CHECK(clear_display());
  ESP_ERROR_CHECK(write_string(0, 0, font_6x8, "Connecting..."));
}

void display_wifi_connection_success(const char *ip) {
  ESP_ERROR_CHECK(clear_display());
  ESP_ERROR_CHECK(write_string(0, 0, font_6x8, ip));
}

void display_update(bool wifi_connected, bool mqtt_connected, const char *ip,
                    const sensor_data_t *data) {
  ESP_ERROR_CHECK(clear_display());
  if (wifi_connected) {
    ESP_ERROR_CHECK(write_string(0, 0, font_6x8, ip));
    if (mqtt_connected) {
      // The rightmost six columns leave a full character gap after a 15-character IPv4 address.
      static const uint8_t checkmark[] = {0x30, 0x60, 0x30, 0x18, 0x0C, 0x06};
      ESP_ERROR_CHECK(set_address(DISPLAY_WIDTH - sizeof(checkmark), 0));
      ESP_ERROR_CHECK(write_data(checkmark, sizeof(checkmark)));
    } else {
      ESP_ERROR_CHECK(write_string(0, 1, font_6x8, "MQTT: Down"));
    }
  } else {
    ESP_ERROR_CHECK(write_string(0, 0, font_6x8, "Wi-Fi offline"));
  }

  char line[32];
  format_temperature(data->temperature, line, sizeof(line));
  ESP_ERROR_CHECK(write_string(0, 2, font_8x16, line));
  format_pressure(patoinhg(data->pressure), line, sizeof(line));
  ESP_ERROR_CHECK(write_string(0, 4, font_8x16, line));
  format_humidity(data->humidity, line, sizeof(line));
  ESP_ERROR_CHECK(write_string(0, 6, font_8x16, line));
}
