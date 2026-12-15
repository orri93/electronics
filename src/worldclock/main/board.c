#include <math.h>
#include <string.h>
#include "driver/dac_oneshot.h"
#include "driver/gpio.h"
#include "driver/ledc.h"
#include "esp_log.h"
#include "esp_rom_sys.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "board.h"

enum { ENCODER_CLK = 15, ENCODER_DT = 32, ENCODER_SW = 33, GREEN = 4, RED = 26 };
static const char *TAG = "board";
static const struct { gpio_num_t clk, dio; } display[] = {{13, 14}, {16, 17}, {18, 19}};
static portMUX_TYPE encoder_lock = portMUX_INITIALIZER_UNLOCKED;
static int encoder_previous, encoder_steps, encoder_delta;
static portMUX_TYPE button_lock = portMUX_INITIALIZER_UNLOCKED;
static int button_presses;
enum { BUTTON_SAMPLE_US = 1000, BUTTON_DEBOUNCE_SAMPLES = 20 };
static dac_oneshot_handle_t dac;
static esp_timer_handle_t audio_timer;
static uint32_t audio_started;
static bool audio_playing;
static SemaphoreHandle_t audio_lock;
static unsigned audio_sound;
static int64_t audio_sample_start, audio_previous_sample;
static unsigned audio_phase;
static uint8_t audio_last_level = 128;

static void display_edge(gpio_num_t pin, int level)
{
    gpio_set_level(pin, level);
    esp_rom_delay_us(75);
}

static bool display_packet(int index, const uint8_t *bytes, int count)
{
    const gpio_num_t clk = display[index].clk, dio = display[index].dio;
    display_edge(dio, 0);
    bool ack = true;
    for (int i = 0; i < count; ++i) {
        uint8_t value = bytes[i];
        for (int bit = 0; bit < 8; ++bit, value >>= 1) {
            display_edge(clk, 0);
            display_edge(dio, value & 1);
            display_edge(clk, 1);
        }
        display_edge(clk, 0);
        display_edge(dio, 1);
        display_edge(clk, 1);
        ack = gpio_get_level(dio) == 0;
        if (!ack) {
            break;
        }
    }
    display_edge(clk, 0);
    display_edge(dio, 0);
    display_edge(clk, 1);
    display_edge(dio, 1);
    return ack;
}

void board_display(int index, int value, int width, bool colon, int brightness)
{
    static const uint8_t digits[] = {0x3f, 0x06, 0x5b, 0x4f, 0x66,
                                     0x6d, 0x7d, 0x07, 0x7f, 0x6f};
    static bool failed[3];
    static uint8_t previous[3][5], previous_brightness[3];
    static bool shown[3];
    uint8_t data[] = {0xc0, 0, 0, 0, 0};
    if (value == DISPLAY_DASHES) {
        for (int i = 1; i <= 4; ++i) {
            data[i] = 0x40;
        }
    } else if (value == DISPLAY_ON) {
        data[2] = digits[0]; // O
        data[3] = 0x54; // n
    } else if (value == DISPLAY_OFF) {
        data[1] = digits[0];
        data[2] = data[3] = 0x71; // F
    } else {
        for (int pos = 0; pos < 4 && (pos < width || value); ++pos, value /= 10) {
            data[4 - pos] = digits[value % 10];
        }
        if (colon) {
            data[2] |= 0x80;
        }
    }
    if (shown[index] && !failed[index] && previous_brightness[index] == brightness &&
        memcmp(previous[index], data, sizeof(data)) == 0) {
        return;
    }
    const uint8_t automatic = 0x40, control = 0x88 | brightness;
    const bool ok = display_packet(index, &automatic, 1) && display_packet(index, data, 5) &&
                    display_packet(index, &control, 1);
    if (!ok && !failed[index]) {
        ESP_LOGW(TAG, "TM1637 display %d did not acknowledge", index + 1);
    }
    if (ok) {
        memcpy(previous[index], data, sizeof(data));
        previous_brightness[index] = brightness;
        shown[index] = true;
    }
    failed[index] = !ok;
}

static int encoder_pins(void)
{
    return (gpio_get_level(ENCODER_DT) << 1) | gpio_get_level(ENCODER_CLK);
}

static void encoder_edge(void *arg)
{
    static const int8_t transition[] = {0, -1, 1, 0, 1, 0, 0, -1,
                                        -1, 0, 0, 1, 0, 1, -1, 0};
    portENTER_CRITICAL_ISR(&encoder_lock);
    const int next = encoder_pins();
    encoder_steps += transition[encoder_previous * 4 + next];
    if (next == 3 && next != encoder_previous) {
        encoder_delta += encoder_steps / 4;
        encoder_steps = 0;
    }
    encoder_previous = next;
    portEXIT_CRITICAL_ISR(&encoder_lock);
}

int board_encoder_delta(void)
{
    portENTER_CRITICAL(&encoder_lock);
    const int delta = encoder_delta;
    encoder_delta = 0;
    portEXIT_CRITICAL(&encoder_lock);
    return delta;
}

// The main loop can stall for tens of milliseconds (TM1637 bit-banging, I2C, Wi-Fi, NVS), so the
// button is sampled and debounced here, independent of it, and each press is latched.
static void button_sample(void *arg)
{
    static bool stable;
    static int mismatches;
    const bool raw = gpio_get_level(ENCODER_SW) == 0;
    if (raw == stable) {
        mismatches = 0;
    } else if (++mismatches >= BUTTON_DEBOUNCE_SAMPLES) {
        mismatches = 0;
        stable = raw;
        if (stable) {
            portENTER_CRITICAL(&button_lock);
            ++button_presses;
            portEXIT_CRITICAL(&button_lock);
        }
    }
}

int board_button_presses(void)
{
    portENTER_CRITICAL(&button_lock);
    const int presses = button_presses;
    button_presses = 0;
    portEXIT_CRITICAL(&button_lock);
    return presses;
}

static void led_channel(ledc_channel_t channel, int duty)
{
    ESP_ERROR_CHECK(ledc_set_duty(LEDC_LOW_SPEED_MODE, channel, duty));
    ESP_ERROR_CHECK(ledc_update_duty(LEDC_LOW_SPEED_MODE, channel));
}

static void led_duty(int green, int red)
{
    led_channel(LEDC_CHANNEL_0, green);
    led_channel(LEDC_CHANNEL_1, red);
}

static int breathe(uint32_t now, int period, int low, int high)
{
    return low + (high - low) * (sinf(6.2831853f * (now % period) / period) + 1) / 2;
}

void board_led(uint32_t now_ms, bool online, bool connecting, bool fault)
{
    if (fault) {
        const unsigned phase = now_ms % 1200;
        led_duty(0, phase < 90 || (phase >= 180 && phase < 270) ? 220 : 0);
    } else if (online) {
        led_duty(breathe(now_ms, 1000, 22, 150), 0);
    } else if (connecting) {
        const int pulse = breathe(now_ms, 550, 8, 120);
        led_duty(pulse, pulse / 2);
    } else {
        led_duty(0, breathe(now_ms, 1500, 4, 100));
    }
}

static void audio_level(uint8_t level)
{
    if (level != audio_last_level) {
        ESP_ERROR_CHECK(dac_oneshot_output_voltage(dac, level));
        audio_last_level = level;
    }
}

static void audio_sample(void *arg)
{
    xSemaphoreTake(audio_lock, portMAX_DELAY);
    if (!audio_playing) {
        xSemaphoreGive(audio_lock);
        return;
    }
    const int64_t now = esp_timer_get_time();
    const unsigned ms = (now - audio_sample_start) / 1000;
    const unsigned sound = audio_sound;
    unsigned hz = 1200;
    if (sound == 1) {
        hz = (ms / 250) % 2 ? 1400 : 900;
    } else if (sound == 2) {
        const unsigned phase = ms % 2000;
        hz = 500 + 1300 * (phase < 1000 ? phase : 2000 - phase) / 1000;
    }
    audio_phase = (audio_phase + (now - audio_previous_sample) * hz) % 1000000;
    audio_previous_sample = now;
    const uint8_t level = (sound == 0 && ms % 500 >= 300) ? 128 : audio_phase < 500000 ? 56 : 200;
    audio_level(level);
    xSemaphoreGive(audio_lock);
}

void board_audio_start(uint32_t now_ms)
{
    xSemaphoreTake(audio_lock, portMAX_DELAY);
    audio_previous_sample = audio_sample_start = esp_timer_get_time();
    audio_phase = 0;
    if (!audio_playing) {
        ESP_ERROR_CHECK(esp_timer_start_periodic(audio_timer, 125));
    }
    audio_started = now_ms;
    audio_playing = true;
    xSemaphoreGive(audio_lock);
}

bool board_audio_stop(void)
{
    xSemaphoreTake(audio_lock, portMAX_DELAY);
    const bool was_playing = audio_playing;
    if (was_playing) {
        audio_playing = false;
        ESP_ERROR_CHECK(esp_timer_stop(audio_timer));
        audio_level(128);
    }
    xSemaphoreGive(audio_lock);
    return was_playing;
}

void board_audio_update(uint32_t now_ms, int sound)
{
    if (audio_playing && now_ms - audio_started >= 60000) {
        board_audio_stop();
    }
    if (audio_sound != sound) {
        xSemaphoreTake(audio_lock, portMAX_DELAY);
        audio_sound = sound;
        xSemaphoreGive(audio_lock);
    }
}

void board_init(void)
{
    uint64_t mask = 0;
    for (int i = 0; i < 3; ++i) {
        mask |= (1ULL << display[i].clk) | (1ULL << display[i].dio);
        gpio_set_level(display[i].clk, 1);
        gpio_set_level(display[i].dio, 1);
    }
    const gpio_config_t displays = {
        .pin_bit_mask = mask, .mode = GPIO_MODE_INPUT_OUTPUT_OD, .pull_up_en = GPIO_PULLUP_ENABLE,
    };
    ESP_ERROR_CHECK(gpio_config(&displays));
    const gpio_config_t encoder = {
        .pin_bit_mask = (1ULL << ENCODER_CLK) | (1ULL << ENCODER_DT) | (1ULL << ENCODER_SW),
        .mode = GPIO_MODE_INPUT, .pull_up_en = GPIO_PULLUP_ENABLE,
    };
    ESP_ERROR_CHECK(gpio_config(&encoder));
    encoder_previous = encoder_pins();
    ESP_ERROR_CHECK(gpio_install_isr_service(0));
    ESP_ERROR_CHECK(gpio_isr_handler_add(ENCODER_CLK, encoder_edge, NULL));
    ESP_ERROR_CHECK(gpio_isr_handler_add(ENCODER_DT, encoder_edge, NULL));
    ESP_ERROR_CHECK(gpio_set_intr_type(ENCODER_CLK, GPIO_INTR_ANYEDGE));
    ESP_ERROR_CHECK(gpio_set_intr_type(ENCODER_DT, GPIO_INTR_ANYEDGE));

    const dac_oneshot_config_t dac_config = {.chan_id = DAC_CHAN_0}; // GPIO25
    ESP_ERROR_CHECK(dac_oneshot_new_channel(&dac_config, &dac));
    ESP_ERROR_CHECK(dac_oneshot_output_voltage(dac, 128));
    audio_lock = xSemaphoreCreateMutex();
    ESP_ERROR_CHECK(audio_lock ? ESP_OK : ESP_ERR_NO_MEM);
    const esp_timer_create_args_t audio_config = {
        .callback = audio_sample, .name = "alarm_audio", .skip_unhandled_events = true,
    };
    ESP_ERROR_CHECK(esp_timer_create(&audio_config, &audio_timer));

    const esp_timer_create_args_t button_config = {
        .callback = button_sample, .name = "button", .skip_unhandled_events = true,
    };
    esp_timer_handle_t button_timer;
    ESP_ERROR_CHECK(esp_timer_create(&button_config, &button_timer));
    ESP_ERROR_CHECK(esp_timer_start_periodic(button_timer, BUTTON_SAMPLE_US));

    const ledc_timer_config_t pwm = {
        .speed_mode = LEDC_LOW_SPEED_MODE, .duty_resolution = LEDC_TIMER_8_BIT,
        .timer_num = LEDC_TIMER_0, .freq_hz = 5000, .clk_cfg = LEDC_AUTO_CLK,
    };
    ESP_ERROR_CHECK(ledc_timer_config(&pwm));
    ledc_channel_config_t light = {
        .gpio_num = GREEN, .speed_mode = LEDC_LOW_SPEED_MODE, .channel = LEDC_CHANNEL_0,
        .timer_sel = LEDC_TIMER_0,
    };
    ESP_ERROR_CHECK(ledc_channel_config(&light));
    light.channel = LEDC_CHANNEL_1;
    light.gpio_num = RED;
    ESP_ERROR_CHECK(ledc_channel_config(&light));
    for (int color = 0; color < 2; ++color) {
        for (int flash = 0; flash < 3; ++flash) {
            led_duty(color == 0 ? 220 : 0, color == 1 ? 220 : 0);
            vTaskDelay(pdMS_TO_TICKS(140));
            led_duty(0, 0);
            vTaskDelay(pdMS_TO_TICKS(140));
        }
    }
}
