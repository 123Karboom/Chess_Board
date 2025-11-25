idf_component_register(SRCS 
                            "src/main.c"  
                            "src/boardControl.c"
                            "src/handlemove.c"
                            "src/smartconfig.c"
                            "src/https.c"
                            "src/SendtoWeb.c"
                       INCLUDE_DIRS 
                            "include"
                       REQUIRES 
                            driver 
                            mbedtls
                            esp_wifi
                            nvs_flash
                            esp_https_server
                            esp_http_client
                            esp_timer)

target_compile_options(${COMPONENT_LIB} PRIVATE -Wno-error=format-truncation)