#include <math.h>
#include <stdbool.h>
#include <stdint.h>

#include "driver/gpio.h"
#include "driver/ledc.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_err.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define PUSH_GPIO GPIO_NUM_27
#define POT_ADC_UNIT ADC_UNIT_1
#define POT_ADC_CHANNEL ADC_CHANNEL_6  // GPIO34
#define LED1_GPIO GPIO_NUM_25
#define LED2_GPIO GPIO_NUM_26

#define LED_PWM_MODE LEDC_LOW_SPEED_MODE
#define LED_PWM_TIMER LEDC_TIMER_0
#define LED_PWM_FREQUENCY_HZ 1000
#define LED_PWM_RESOLUTION LEDC_TIMER_10_BIT
#define LED1_PWM_CHANNEL LEDC_CHANNEL_0
#define LED2_PWM_CHANNEL LEDC_CHANNEL_1
#define LED_PWM_MAX_DUTY ((1U << LED_PWM_RESOLUTION) - 1U)

#define PWM_UPDATE_US 1000
#define DEBOUNCE_US 20000
#define POT_SAMPLE_US 20000
#define FADE_MIN_US 200000
#define FADE_MAX_US 2000000
#define ADC_MAX_VALUE 4095
#define TWO_PI 6.28318530718f

static void set_led_duty(ledc_channel_t channel, uint32_t duty)
{
  ESP_ERROR_CHECK(ledc_set_duty(LED_PWM_MODE, channel, duty));
  ESP_ERROR_CHECK(ledc_update_duty(LED_PWM_MODE, channel));
}

static void wake_fade_task(void *arg)
{
  xTaskNotifyGive(arg);
}

void app_main(void)
{
  const gpio_config_t push_config = {
    .pin_bit_mask = 1ULL << PUSH_GPIO,
    .mode = GPIO_MODE_INPUT,
    .pull_up_en = GPIO_PULLUP_ENABLE,
    .pull_down_en = GPIO_PULLDOWN_DISABLE,
    .intr_type = GPIO_INTR_DISABLE,
  };
  ESP_ERROR_CHECK(gpio_config(&push_config));

  const adc_oneshot_unit_init_cfg_t adc_config = {
    .unit_id = POT_ADC_UNIT,
  };
  adc_oneshot_unit_handle_t pot_adc;
  ESP_ERROR_CHECK(adc_oneshot_new_unit(&adc_config, &pot_adc));

  const adc_oneshot_chan_cfg_t pot_config = {
    .atten = ADC_ATTEN_DB_12,
    .bitwidth = ADC_BITWIDTH_12,
  };
  ESP_ERROR_CHECK(adc_oneshot_config_channel(
    pot_adc, POT_ADC_CHANNEL, &pot_config));

  const ledc_timer_config_t pwm_timer_config = {
    .speed_mode = LED_PWM_MODE,
    .duty_resolution = LED_PWM_RESOLUTION,
    .timer_num = LED_PWM_TIMER,
    .freq_hz = LED_PWM_FREQUENCY_HZ,
    .clk_cfg = LEDC_AUTO_CLK,
  };
  ESP_ERROR_CHECK(ledc_timer_config(&pwm_timer_config));

  ledc_channel_config_t pwm_channel_config = {
    .gpio_num = LED1_GPIO,
    .speed_mode = LED_PWM_MODE,
    .channel = LED1_PWM_CHANNEL,
    .timer_sel = LED_PWM_TIMER,
    .duty = LED_PWM_MAX_DUTY,
    .hpoint = 0,
  };
  ESP_ERROR_CHECK(ledc_channel_config(&pwm_channel_config));

  pwm_channel_config.gpio_num = LED2_GPIO;
  pwm_channel_config.channel = LED2_PWM_CHANNEL;
  pwm_channel_config.duty = 0;
  ESP_ERROR_CHECK(ledc_channel_config(&pwm_channel_config));

  bool raw_pressed = false;
  bool stable_pressed = false;
  ledc_channel_t selected_led = LED1_PWM_CHANNEL;
  float phase = 0.0f;
  int64_t fade_period_us = 1000000;
  int64_t last_pwm_at = esp_timer_get_time();
  int64_t last_pot_at = last_pwm_at;
  int64_t raw_changed_at = last_pwm_at;

  // Use a timer so PWM updates do not depend on the FreeRTOS tick rate.
  const esp_timer_create_args_t update_timer_config = {
    .callback = wake_fade_task,
    .arg = xTaskGetCurrentTaskHandle(),
    .dispatch_method = ESP_TIMER_TASK,
    .name = "led_fade",
    .skip_unhandled_events = true,
  };
  esp_timer_handle_t update_timer;
  ESP_ERROR_CHECK(esp_timer_create(&update_timer_config, &update_timer));
  ESP_ERROR_CHECK(esp_timer_start_periodic(update_timer, PWM_UPDATE_US));

  while (true) {
    ulTaskNotifyTake(pdTRUE, portMAX_DELAY);

    const int64_t now = esp_timer_get_time();
    const int64_t elapsed_us = now - last_pwm_at;
    last_pwm_at = now;

    // Keep the current phase when the potentiometer changes the period.
    phase += (float)(elapsed_us % fade_period_us) / (float)fade_period_us;
    if (phase >= 1.0f) {
      phase -= 1.0f;
    }

    const bool pressed = gpio_get_level(PUSH_GPIO) == 0;
    if (pressed != raw_pressed) {
      raw_pressed = pressed;
      raw_changed_at = now;
    }

    if (raw_pressed != stable_pressed && now - raw_changed_at >= DEBOUNCE_US) {
      stable_pressed = raw_pressed;
      if (stable_pressed) {
        set_led_duty(selected_led, 0);
        selected_led = selected_led == LED1_PWM_CHANNEL
          ? LED2_PWM_CHANNEL : LED1_PWM_CHANNEL;
        phase = 0.0f;
      }
    }

    if (now - last_pot_at >= POT_SAMPLE_US) {
      int pot_value;
      ESP_ERROR_CHECK(adc_oneshot_read(pot_adc, POT_ADC_CHANNEL, &pot_value));
      fade_period_us = FADE_MIN_US
        + (int64_t)pot_value * (FADE_MAX_US - FADE_MIN_US) / ADC_MAX_VALUE;
      last_pot_at = now;
    }

    const float brightness = 0.5f * (1.0f + cosf(TWO_PI * phase));
    const uint32_t duty = (uint32_t)(brightness * LED_PWM_MAX_DUTY + 0.5f);
    set_led_duty(selected_led, duty);
  }
}
