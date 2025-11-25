#ifndef BOARD_CONTROL_H
#define BOARD_CONTROL_H

#include <stdint.h>
#include <stdbool.h>
#include "declare.h"
#include "string.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "esp_rom_sys.h"
#include "esp_attr.h"

#define BUTTON 4
extern volatile bool button_pressed;

extern void readHall(uint8_t read_hall_arr[]);
extern void initGPIO();
extern void initBUTTON();
extern void IRAM_ATTR button_isr_handler(void *arg);

// extern SemaphoreHandle_t hallMutex;

#endif