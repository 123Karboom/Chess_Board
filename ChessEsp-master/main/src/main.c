#include "declare.h"
// #include "stdio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "driver/gpio.h"
#include "smartconfig.h"
#include "nvs_flash.h"
#include "https.h"
#include "boardControl.h"
#include "SendtoWeb.h"


#define BLINK_GPIO 2

void app_main(void)
{
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND)
    {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    initGPIO();
    initBUTTON();
    
    gpio_reset_pin(BLINK_GPIO);
    gpio_set_direction(BLINK_GPIO, GPIO_MODE_OUTPUT);
    gpio_set_level(BLINK_GPIO, 0);
    
    wifi_init();
    initShadowBoard();
    moveQueue = xQueueCreate(20, sizeof(move_t));
    if(!moveQueue){
        ESP_LOGE("ERRORQUEUE", "Không tạo được moveQueue!");
    }
    
    // xTaskCreate(post_task, "post_task", 4096, NULL, 3, NULL);
    // xTaskCreate(led_task, "lead_task", 4096, NULL, 2, NULL);
    xTaskCreate(auto_sensing_task, "auto_task", 4096, NULL, 10, NULL);
    // xTaskCreate(move_logic_task, "logic_task", 2048, NULL, 5, NULL);
    xTaskCreatePinnedToCore(post_task, "post_task", 4096, NULL, 5, NULL, 1);
}

// void vApplicationStackOverflowHook(TaskHandle_t xTask, char *pcTaskName)
// {
//     ESP_LOGE("STACK", "Stack overflow detected in task: %s", pcTaskName);
//     esp_restart(); // hoặc xử lý theo ý bạn
// }