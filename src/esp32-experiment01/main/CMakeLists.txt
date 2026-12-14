idf_component_register(
  SRCS "esp32-experiment01.c"
  INCLUDE_DIRS "."
  PRIV_REQUIRES esp_driver_gpio esp_adc esp_driver_ledc esp_timer
)
