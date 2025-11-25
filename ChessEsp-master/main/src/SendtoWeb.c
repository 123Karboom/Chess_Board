#include "SendtoWeb.h"

#define TAG "SEND_TO_SERVER"

void client_post_function(char *move){
    // const char *move_json = "{\"uci\":\"e2e4\"}"; //test
    char json_buf[128];
    snprintf(json_buf, sizeof(json_buf), "{\"uci\":\"%s\"}", move);

    esp_http_client_config_t cfg_post = {
        .url = "https://chessweb-c9hc.onrender.com/move",
        .method = HTTP_METHOD_POST,
        .cert_pem = R4, //gg root
        .event_handler = client_handler,
    };

    esp_http_client_handle_t client = esp_http_client_init(&cfg_post);

    esp_http_client_set_post_field(client, json_buf, strlen(json_buf));
    esp_http_client_set_header(client, "Content-Type", "application/json");

    esp_err_t err = esp_http_client_perform(client);
    if (err == ESP_OK)
    {
        ESP_LOGI(TAG, "POST Status = %d, content_length = %d",
                 esp_http_client_get_status_code(client),
                 esp_http_client_get_content_length(client));
    }
    else{
        ESP_LOGE(TAG, "HTTP POST failed: %s", esp_err_to_name(err));
    }
    
    esp_http_client_cleanup(client);
}

// void post_to_server(void *params){
//     move_t mv = *(move_t*)arg; //receive move
//     free(arg); //free memory

//     vTaskDelay(pdMS_TO_TICKS(120000));

//     char move_str[16];
//     snprintf(move_str, sizeof(move_str), mv.start, mv.end);
//     ESP_LOGI(TAG, "Sending move to server after 2m", move_str);
//     client_post_function();

//     vTaskDelete(); //delete TASK
// }

void post_task(void *params){
    move_t mv;
    ESP_LOGI("SEND_TO_SERVER", "post_task running");
    ESP_LOGI("DEBUG_QUEUE", "post_task sees queue=%p", moveQueue); 
    while(1){
        // if(xQueueReceive(moveQueue, &mv, portMAX_DELAY) == pdPASS){
        //     ESP_LOGI("SEND_TO_SERVER", "Task post move to server ");

        //     vTaskDelay(pdMS_TO_TICKS(60000));

        //     char move_str[16];
        //     snprintf(move_str, sizeof(move_str), "%s%s", mv.start, mv.end);
        //     ESP_LOGI(TAG, "Sending move to server after 2m: %s", move_str);
        //     client_post_function(move_str);
        //     // vTaskDelay(pdMS_TO_TICKS(200));
        //     // ESP_LOGI(TAG, "Move received: %s to %s", mv.start, mv.end);
        // }
        // // ESP_LOGI(TAG, "Tick: %d - Delay 5ms\n", (int)xTaskGetTickCount());
        UBaseType_t queue_count = uxQueueMessagesWaiting(moveQueue);
        ESP_LOGI("DEBUG_QUEUE", "Messages in queue: %d", queue_count);

        if(queue_count > 0){
            if(xQueuePeek(moveQueue, &mv, 0) == pdPASS){
                TickType_t now = xTaskGetTickCount();
                // ESP_LOGI("DEBUG_QUEUE", "Peeked move: %s%s, send_time=%u, now=%u", mv.start, mv.end, (unsigned)mv.send_time, (unsigned)now);
                
                if(now >= mv.send_time){
                    if(xQueueReceive(moveQueue, &mv, 0) == pdPASS){//get first move from queue
                        char move_str[16];
                        snprintf(move_str, sizeof(move_str), "%s%s", mv.start, mv.end);
                        ESP_LOGI(TAG, "Sending move to server after 2m: %s", move_str);
                        client_post_function(move_str);
                    } 
                }
                else{
                    TickType_t delay = mv.send_time - now;
                    vTaskDelay(delay > pdMS_TO_TICKS(50) ? pdMS_TO_TICKS(50) : delay);
                }
            }
        }
        else{
            vTaskDelay(pdMS_TO_TICKS(50));// queue empty, wait
        }
    }
}