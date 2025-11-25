#include "smartconfig.h"

#define TAG "WIFI_CONNECTED"

static const int CONNECTED_BIT = BIT0;
static const int ESPTOUCH_DONE_BIT = BIT1;
#define BLINK_GPIO 2
// FreeRTOS event group to signal when we are connected & ready to make a request 
EventGroupHandle_t s_wifi_event_group;

void event_handler(void *event_handler_arg, esp_event_base_t event_base, int32_t event_id, void *event_data){
    if(event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_START){
        ESP_LOGI(TAG, "Wifi connecting...\n");
        xTaskCreate(smartconfig_task, "smartconfig_task", 4096, NULL, 3, NULL);
    }
    else if(event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_DISCONNECTED){
        wifi_event_sta_disconnected_t *disc = (wifi_event_sta_disconnected_t*)event_data;
        ESP_LOGE(TAG, "Disconnected reason: %d", disc->reason);
        esp_wifi_connect();
        xEventGroupClearBits(s_wifi_event_group, CONNECTED_BIT | LED_BLINK_BIT | SEND_POST_BIT);
    }
    else if(event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP){
        ESP_LOGI(TAG, "Wifi got ip...\n");
        xEventGroupSetBits(s_wifi_event_group, CONNECTED_BIT | LED_BLINK_BIT | SEND_POST_BIT);
    }
    else if(event_base == SC_EVENT && event_id == SC_EVENT_SCAN_DONE){
        ESP_LOGI(TAG, "Scan done");
    }
    else if(event_base == SC_EVENT && event_id == SC_EVENT_FOUND_CHANNEL){
        ESP_LOGI(TAG, "Found channel");
    }
    else if(event_base == SC_EVENT && event_id == SC_EVENT_GOT_SSID_PSWD){
        ESP_LOGI(TAG, "Got SSID and Password");

        smartconfig_event_got_ssid_pswd_t *evt = (smartconfig_event_got_ssid_pswd_t *)event_data;
        wifi_config_t wifi_config;
        memset(&wifi_config, 0, sizeof(wifi_config));

        // uint8_t ssid[33] = {0};
        // uint8_t password[65] = {0};
        // uint8_t rvd_data[33] = {0};

        memcpy(wifi_config.sta.ssid, evt->ssid, sizeof(wifi_config.sta.ssid));
        memcpy(wifi_config.sta.password, evt->password, sizeof(wifi_config.sta.password));

        ESP_LOGI(TAG, "SSID %s\n", wifi_config.sta.ssid);
        ESP_LOGI(TAG, "PASS: %s\n", wifi_config.sta.password);

        ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifi_config));
        esp_wifi_connect();

        xEventGroupSetBits(s_wifi_event_group, ESPTOUCH_DONE_BIT);
    }
}

void wifi_init(){
    ESP_ERROR_CHECK(esp_netif_init());//TCP/IP initation s1.1
    s_wifi_event_group = xEventGroupCreate();
    ESP_ERROR_CHECK(esp_event_loop_create_default()); //event loop
    esp_netif_t *sta_netif = esp_netif_create_default_wifi_sta(); //wifi station s1.3
    assert(sta_netif);

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg)); //init wifi

    ESP_ERROR_CHECK(esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, &event_handler, NULL));
    ESP_ERROR_CHECK(esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, &event_handler, NULL));
    ESP_ERROR_CHECK(esp_event_handler_register(SC_EVENT, ESP_EVENT_ANY_ID, &event_handler, NULL));

    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA)); // set sta mode
    ESP_ERROR_CHECK(esp_wifi_start()); //start wifi driver
}

void smartconfig_task(void *params){
    EventBits_t bits;
    ESP_ERROR_CHECK(esp_smartconfig_set_type(SC_TYPE_ESPTOUCH)); //set protocol type
    smartconfig_start_config_t cfg = SMARTCONFIG_START_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_smartconfig_start(&cfg));
    while (1)
    {
        bits = xEventGroupWaitBits(s_wifi_event_group, CONNECTED_BIT | ESPTOUCH_DONE_BIT, true, false, portMAX_DELAY);
        if(bits & CONNECTED_BIT){
            ESP_LOGI(TAG, "Wifi connected to AP");
        }
        if(bits & ESPTOUCH_DONE_BIT){
            ESP_LOGI(TAG, "SmartConfig over");
            esp_smartconfig_stop();
            vTaskDelete(NULL);
        }
    }
}

void led_task(void *params)
{
    while (1) {
        EventBits_t bits = xEventGroupGetBits(s_wifi_event_group);
        //debug
        // ESP_LOGI(TAG, "Tick: %d, EventBits: 0x%lx\n", (int)xTaskGetTickCount(), (unsigned long)bits);
        if (bits & LED_BLINK_BIT) { // chỉ nhấp nháy khi kết nối
            // ESP_LOGI(TAG, "LED ON\n");
            gpio_set_level(BLINK_GPIO, 1);
            vTaskDelay(500 / portTICK_PERIOD_MS);

            // ESP_LOGI(TAG, "LED OFF\n");
            gpio_set_level(BLINK_GPIO, 0);
            vTaskDelay(500 / portTICK_PERIOD_MS);
        } else {
            gpio_set_level(BLINK_GPIO, 0); //OFF LED(DISCONNETED)
            // ESP_LOGI(TAG, "LED OFF (DISCONNECTED)\n");
            vTaskDelay(100 / portTICK_PERIOD_MS);
        }
    }
}

