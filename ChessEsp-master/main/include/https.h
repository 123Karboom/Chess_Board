#ifndef HTTPS_H
#define HTTPS_H

#include "cert.h"
#include "esp_http_client.h"
#include "esp_https_server.h"
#include "esp_log.h"
#include "declare.h"

extern esp_err_t client_handler(esp_http_client_event_handle_t);

#endif