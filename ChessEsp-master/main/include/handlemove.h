#ifndef HANDLE_MOVE_H
#define HANDLE_MOVE_H

#include "declare.h"
#include "boardControl.h"
#include "esp_log.h"
#include "stdio.h"
#include "freertos/queue.h"
#include "esp_timer.h"
#include "math.h"
#include "declare.h"

#define MAX_MOVE_INPUT_LENGTH 10

typedef struct 
{
    char start[3];
    char end[3];
    bool isCapture;
    bool isPassant;
    bool isCastle;
    TickType_t send_time;
}move_t;

extern QueueHandle_t moveQueue; //queue to save move

extern void hallToBoard(uint8_t hall[8], uint8_t board[8][8]);
extern int countChanged(uint8_t before[8][8], uint8_t after[8][8]);
extern void initShadowBoard();
extern void auto_sensing_task(void *params);
extern move_t handle_move();
extern void move_logic_task(void *params);
extern inline char get_shadow_piece(int col, int row);
extern inline void set_shadow_piece(int col, int row, char piece);
extern void coord_to_sq(char *out, int col, int row);
extern void print_shadow_board();
extern void add_lifted(int col, int row);
extern void add_placed(int col, int row);

#endif