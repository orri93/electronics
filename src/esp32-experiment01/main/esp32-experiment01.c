#include "driver/gpio.h"
#include "driver/ledc.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_err.h"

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

static adc_oneshot_unit_handle_t pot_adc;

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
  ESP_ERROR_CHECK(adc_oneshot_new_unit(&adc_config, &pot_adc));

  const adc_oneshot_chan_cfg_t pot_config = {
    .atten = ADC_ATTEN_DB_12,
    .bitwidth = ADC_BITWIDTH_DEFAULT,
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
    .duty = 0,
    .hpoint = 0,
  };
  ESP_ERROR_CHECK(ledc_channel_config(&pwm_channel_config));

  pwm_channel_config.gpio_num = LED2_GPIO;
  pwm_channel_config.channel = LED2_PWM_CHANNEL;
  ESP_ERROR_CHECK(ledc_channel_config(&pwm_channel_config));
}
