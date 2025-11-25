#ifndef SMART_CONFIG_H
#define SMART_CONFIG_H

#include "esp_smartconfig.h"
#include "esp_wifi.h"
#include "esp_log.h"
#include "driver/gpio.h"
#include "freertos/event_groups.h"
#include "https.h"
#include "declare.h"

#define LED_BLINK_BIT BIT2
#define SEND_POST_BIT BIT3

extern EventGroupHandle_t s_wifi_event_group;

extern void event_handler(void *event_handler_arg, esp_event_base_t event_base, int32_t event_id, void *event_data);
extern void wifi_init();
extern void smartconfig_task(void *params);
extern void led_task(void *params);

#endif