#pragma once

#include <stdbool.h>

#include "esp_err.h"
#include "esp_netif_ip_addr.h"
#include "sdkconfig.h"

esp_err_t wifi_init(void);
void wifi_retry_if_due(void);
bool wifi_is_configured(void);
bool wifi_is_connected(void);
esp_ip4_addr_t wifi_ip(void);

#if CONFIG_IAM_DEEP_SLEEP
esp_err_t wifi_stop(void);
#endif
