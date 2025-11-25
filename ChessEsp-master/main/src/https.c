#include "https.h"

static const char *TAG = "HTTPS";

esp_err_t client_handler(esp_http_client_event_handle_t evt){
    switch (evt->event_id)
    {
    case HTTP_EVENT_ON_DATA:
        printf("Client HTTP_EVENT_ON_DATA: %.*s\n", evt->data_len, (char *)evt->data);
        break;
    
    default:
        break;
    }
    return ESP_OK;
}

