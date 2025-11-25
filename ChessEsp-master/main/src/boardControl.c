#include"boardControl.h"

#define HALL_ROW_S0 16
#define HALL_ROW_S1 17
#define HALL_ROW_S2 5
#define HALL_COL_S0 18
#define HALL_COL_S1 19
#define HALL_COL_S2 21
#define ROW_OUT 33

volatile bool button_pressed = false;

void IRAM_ATTR button_isr_handler(void *arg){
    button_pressed = true;
}

void initGPIO(){
    //init gpio
    gpio_reset_pin(HALL_COL_S0);
    gpio_reset_pin(HALL_COL_S1);
    gpio_reset_pin(HALL_COL_S2);
    gpio_reset_pin(HALL_ROW_S0);
    gpio_reset_pin(HALL_ROW_S1);
    gpio_reset_pin(HALL_ROW_S2);

    gpio_set_direction(HALL_COL_S0, GPIO_MODE_OUTPUT);
    gpio_set_direction(HALL_COL_S1, GPIO_MODE_OUTPUT);
    gpio_set_direction(HALL_COL_S2, GPIO_MODE_OUTPUT);
    gpio_set_direction(HALL_ROW_S0, GPIO_MODE_OUTPUT);
    gpio_set_direction(HALL_ROW_S1, GPIO_MODE_OUTPUT);
    gpio_set_direction(HALL_ROW_S2, GPIO_MODE_OUTPUT);

    gpio_reset_pin(ROW_OUT);
    gpio_set_direction(ROW_OUT , GPIO_MODE_INPUT);

    //define button
    // gpio_reset_pin(BUTTON);
    // gpio_set_direction(BUTTON, GPIO_MODE_INPUT);
    // gpio_pullup_en(BUTTON);
}

void initBUTTON(){
    // gpio_reset_pin(BUTTON);
    // gpio_set_direction(BUTTON, GPIO_MODE_INPUT); 

    gpio_config_t io = {
        .pin_bit_mask = 1ULL << BUTTON,
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_NEGEDGE
    };
    gpio_config(&io);

    gpio_install_isr_service(ESP_INTR_FLAG_IRAM);
    gpio_isr_handler_add(BUTTON, button_isr_handler, NULL);
}

//read state of hall sensor
void readHall(uint8_t read_hall_arr[]){
    int hall_val = 0;

    //initialize array to 0
    for(int i = 0;i < 8;i++){
        read_hall_arr[i] = 0x00;
    }
    //sleep_ms(20);
    for(int col_index = 0; col_index < 8; col_index++){
    // int col_index = 0;
        bool cbit0 = (col_index & (1 << 0)) != 0;
        bool cbit1 = (col_index & (1 << 1)) != 0;
        bool cbit2 = (col_index & (1 << 2)) != 0;

        gpio_set_level(HALL_COL_S0, cbit0);
        gpio_set_level(HALL_COL_S1, cbit1);
        gpio_set_level(HALL_COL_S2, cbit2);
        // printf("Bit col: %d%d%d\n",cbit2, cbit1, cbit0);
        esp_rom_delay_us(50);
        // vTaskDelay(pdMS_TO_TICKS(1));
        // vTaskDelay(1);
        for(int row_index = 0; row_index < 8; row_index++){
            bool rbit0 = (row_index & (1 << 0)) != 0;
            bool rbit1 = (row_index & (1 << 1)) != 0;
            bool rbit2 = (row_index & (1 << 2)) != 0;
            
            gpio_set_level(HALL_ROW_S0, rbit0);
            gpio_set_level(HALL_ROW_S1, rbit1);
            gpio_set_level(HALL_ROW_S2, rbit2);
            // printf("Bit rows: %d%d%d\n",rbit2, rbit1, rbit0); 
            esp_rom_delay_us(50);
            // vTaskDelay(1);
            hall_val = gpio_get_level(ROW_OUT);

            //printf("Row: %d, Columns: %d, Hall value: %d\n",row_index, col_index, hall_val);
            if(hall_val == 0){
                read_hall_arr[col_index] |= 1UL << row_index;
            }
            // vTaskDelay(pdMS_TO_TICKS(1));
        }
    }
}
