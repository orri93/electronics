idf_component_register(SRCS "worldclock.c" "board.c" "rtc.c" "web.c" "clock_time.c"
                       EMBED_TXTFILES "index.html"
                       PRIV_REQUIRES esp_driver_gpio esp_driver_i2c esp_driver_dac
                                     esp_driver_ledc esp_timer esp_wifi esp_event
                                     esp_netif esp_http_server lwip esp_rom)
