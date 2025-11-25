#include "handlemove.h"

#define POLL_US 200
#define STABLE_TIMER_MS 700
#define TAGMOVE "MOVE"

static const char rows[] = {'a', 'b', 'c', 'd', 'e', 'f', 'g', 'h'};
static char shadow_board[8][8];
int lifted_c[16], lifted_r[16], lifted_count = 0;
int placed_c[16], placed_r[16], placed_count = 0;
QueueHandle_t moveQueue = NULL;

void initShadowBoard()
{
    const char init[8][8] = {
        {'r', 'n', 'b', 'q', 'k', 'b', 'n', 'r'},
        {'p', 'p', 'p', 'p', 'p', 'p', 'p', 'p'},
        {' ', ' ', ' ', ' ', ' ', ' ', ' ', ' '},
        {' ', ' ', ' ', ' ', ' ', ' ', ' ', ' '},
        {' ', ' ', ' ', ' ', ' ', ' ', ' ', ' '},
        {' ', ' ', ' ', ' ', ' ', ' ', ' ', ' '},
        {'P', 'P', 'P', 'P', 'P', 'P', 'P', 'P'},
        {'R', 'N', 'B', 'Q', 'K', 'B', 'N', 'R'}};
    memcpy(shadow_board, init, sizeof(shadow_board));
}
void initBoardHall(uint8_t board[8])
{
    for (int col = 0; col < 8; col++)
    {
        board[col] = 0;
        for (int row = 0; row < 8; row++)
        {
            char piece = shadow_board[7 - row][col];
            if (piece != ' ')
            {
                board[col] |= 1 << row;
            }
        }
    }
}

// copy hall sensor matrix to board state
void hallToBoard(uint8_t hall[8], uint8_t board[8][8])
{
    for (int col_index = 0; col_index < 8; col_index++)
    {
        for (int row_index = 0; row_index < 8; row_index++)
        {
            board[col_index][row_index] = (hall[col_index] >> row_index) & 1;
        }
    }
}

int countChanged(uint8_t before[8][8], uint8_t after[8][8])
{
    int count = 0;
    for (int col_index = 0; col_index < 8; col_index++)
    {
        for (int row_index = 0; row_index < 8; row_index++)
        {
            if (before[col_index][row_index] != after[col_index][row_index])
            {
                count++;
            }
        }
    }
    return count;
}

inline char get_shadow_piece(int col, int row)
{
    return shadow_board[7 - row][col];
}

inline void set_shadow_piece(int col, int row, char piece)
{
    shadow_board[7 - row][col] = piece;
}

void coord_to_sq(char *buf, int col, int row)
{
    // snprintf(buf, 3, "%c%d", rows[col], row + 1);
    buf[0] = 'a' + col;
    buf[1] = '1' + row;
    buf[2] = '\0';
}

void add_lifted(int col, int row)
{
    lifted_c[lifted_count] = col;
    lifted_r[lifted_count] = row;
    lifted_count++;
    ESP_LOGD(TAGMOVE, "Event LIFT at %c%d", rows[col], row + 1);
}

void add_placed(int col, int row)
{
    placed_c[placed_count] = col;
    placed_r[placed_count] = row;
    placed_count++;
    ESP_LOGD(TAGMOVE, "Event LIFT at %c%d", rows[col], row + 1);
}

void auto_sensing_task(void *params)
{
    uint8_t hall_prev[8] = {0}, hall_now[8] = {0};

    initBoardHall(hall_prev);

    ESP_LOGI(TAGMOVE, "Auto-sensing đã sẵn sàng.");
    while (1)
    {
        readHall(hall_now);

        // detect lifted, placed
        for (int col_index = 0; col_index < 8; col_index++)
        {
            for (int row_index = 0; row_index < 8; row_index++)
            {
                bool lifted = (hall_prev[col_index] & (1 << row_index)) && !(hall_now[col_index] & (1 << row_index));
                bool placed = !(hall_prev[col_index] & (1 << row_index)) && (hall_now[col_index] & (1 << row_index));
                if (lifted)
                    add_lifted(col_index, row_index);
                if (placed)
                    add_placed(col_index, row_index);
            }
        }

        for (int i = 0; i < 8; i++)
        { // update board
            hall_prev[i] = hall_now[i];
        }

        if (button_pressed)
        {
            ESP_LOGI("BTN", "Button pressed!");
            button_pressed = false;

            move_t mv;
            mv = handle_move();

            if (strlen(mv.start) > 0){
                mv.send_time = xTaskGetTickCount() + pdMS_TO_TICKS(60000);
                // ESP_LOGI(TAGMOVE, "Before send: queue=%p, messages=%d", moveQueue, uxQueueMessagesWaiting(moveQueue));
                if (moveQueue == NULL){
                    ESP_LOGE(TAGMOVE, "Queue not created yet!");
                }
                if (xQueueSend(moveQueue, &mv, pdMS_TO_TICKS(10)) == pdPASS){
                    ESP_LOGI(TAGMOVE, "Messages now in queue: %d", uxQueueMessagesWaiting(moveQueue));
                    ESP_LOGI(TAGMOVE, "Detected move: %s%s %s", mv.start, mv.end, mv.isCapture ? "(capture)" : "");
                }else{
                    ESP_LOGE(TAGMOVE, "Queue full! Cannot enqueue move %s%s", mv.start, mv.end);
                }
            }
            else{
                ESP_LOGW(TAGMOVE, "Not move(lifted=%d placed=%d)", lifted_count, placed_count);
            }
            lifted_count = placed_count = 0;
        }
        // memcpy(board_prev, board_curr, sizeof(board_prev));
        vTaskDelay(pdMS_TO_TICKS(1));
    }
}

move_t handle_move()
{
    move_t mv = {0};
    strcpy(mv.start, "");
    strcpy(mv.end, "");
    mv.isCastle = false;
    mv.isCapture = false;
    mv.isPassant = false;

    char tmp_start[5], tmp_end[5];

    //---------------- NORMAL MOVE --------------
    if (lifted_count == 1 && placed_count == 1)
    {
        int from_c = lifted_c[0], from_r = lifted_r[0];
        int to_c = placed_c[0], to_r = placed_r[0];

        coord_to_sq(tmp_start, from_c, from_r);
        coord_to_sq(tmp_end, to_c, to_r);

        strncpy(mv.start, tmp_start, sizeof(mv.start) - 1);
        strncpy(mv.end, tmp_end, sizeof(mv.end) - 1);

        // check capture
        char target = get_shadow_piece(to_c, to_r);
        if (target != ' ')
        {
            mv.isCapture = true;
        }

        char moving_piece = get_shadow_piece(from_c, from_r);
        set_shadow_piece(to_c, to_r, moving_piece);
        set_shadow_piece(from_c, from_r, ' ');

        print_shadow_board();
        return mv;
    }

    //---------------CAPTURE MOVE----------------------
    else if (lifted_count == 2 && placed_count == 1)
    {
        int to_c = placed_c[0], to_r = placed_r[0];

        // Determine the piece attack
        int attacker_idx = -1;
        for (int i = 0; i < lifted_count; i++)
        {
            int lc = lifted_c[i], lr = lifted_r[i];
            char p = get_shadow_piece(lc, lr);
            if (p != ' ')
            {
                attacker_idx = i;
                break;
            }
        }
        // fallback: pick first lifted not equal to placed
        if (attacker_idx == -1)
        {
            for (int i = 0; i < lifted_count; i++)
            {
                if (!(lifted_c[i] == to_c && lifted_r[i] == to_r))
                {
                    attacker_idx = i;
                    break;
                }
            }
            if (attacker_idx == -1)
                attacker_idx = 0;
        }

        int from_c = lifted_c[attacker_idx], from_r = lifted_r[attacker_idx];
        coord_to_sq(tmp_start, from_c, from_r);
        coord_to_sq(tmp_end, to_c, to_r);

        strncpy(mv.start, tmp_start, sizeof(mv.start) - 1);
        strncpy(mv.end, tmp_end, sizeof(mv.end) - 1);
        mv.isCapture = true;

        // determine victim origin: any other lifted square (prefer one that had piece)
        int victim_idx = -1;
        for (int i = 0; i < lifted_count; i++)
        {
            if (i == attacker_idx)
                continue;
            int lc = lifted_c[i], lr = lifted_r[i];
            char p = get_shadow_piece(lc, lr);
            if (p != ' ')
            {
                victim_idx = i;
                break;
            }
        }

        if (victim_idx == -1)
        {
            for (int i = 0; i < lifted_count; i++)
            {
                if (i == attacker_idx)
                    continue;
                victim_idx = i;
                break;
            }
        }

        char moving_piece = get_shadow_piece(from_c, from_r);
        set_shadow_piece(from_c, from_r, ' ');
        if (victim_idx != -1)
        {
            set_shadow_piece(lifted_c[victim_idx], lifted_r[victim_idx], ' ');
        }
        set_shadow_piece(to_c, to_r, moving_piece);

        print_shadow_board();
        return mv;
    }
    //---------------------CASTLING---------------------
    else if (lifted_count == 2 && placed_count == 2)
    {
        int king_idx = -1, rook_idx = -1;

        // get the position of king and rook
        for (int i = 0; i < 2; i++)
        {
            char p = get_shadow_piece(lifted_c[i], lifted_r[i]);
            if (p == 'k' || p == 'K')
            {
                king_idx = i;
            }
            else
            {
                rook_idx = i;
            }
        }

        if (king_idx != -1 && rook_idx != -1)
        {
            int king_from_c = lifted_c[king_idx], king_from_r = lifted_r[king_idx]; // get the position of king

            int king_to_j = -1;
            for (int j = 0; j < 2; j++)
            {
                if (placed_r[j] == king_from_r)
                {
                    int disk_to_k = abs(king_from_c - placed_c[j]);
                    if (disk_to_k == 2)
                    { // distance = 2=> king
                        king_to_j = j;
                    }
                }
            }
            int rook_j = 1 - king_to_j; // rook
            int rook_to_c = placed_c[rook_j], rook_to_r = placed_r[rook_j];
            int king_to_c = placed_c[king_to_j], king_to_r = placed_r[king_to_j];

            coord_to_sq(tmp_start, lifted_c[king_idx], lifted_r[king_idx]);
            coord_to_sq(tmp_end, king_to_c, king_to_r);

            strncpy(mv.start, tmp_start, sizeof(mv.start) - 1);
            strncpy(mv.end, tmp_end, sizeof(mv.end) - 1);
            mv.isCastle = true;

            char king_piece = get_shadow_piece(lifted_c[king_idx], lifted_r[king_idx]);
            char rook_piece = get_shadow_piece(lifted_c[rook_idx], lifted_r[rook_idx]);

            set_shadow_piece(lifted_c[king_idx], lifted_r[king_idx], ' ');
            set_shadow_piece(lifted_c[rook_idx], lifted_r[rook_idx], ' ');
            set_shadow_piece(king_to_c, king_to_r, king_piece);
            set_shadow_piece(rook_to_c, rook_to_r, rook_piece);

            print_shadow_board();
            return mv;
        }
    }
    return mv;
}

void print_shadow_board()
{
    ESP_LOGI(TAGMOVE, "Current shadow_board:");

    for (int r = 0; r < 8; r++)
    {
        char line[64];
        int pos = 0;
        // add number of row
        pos += snprintf(line + pos, sizeof(line) - pos, "%d ", 8 - r);
        // column a->h
        for (int c = 0; c < 8; c++)
        {
            char piece = shadow_board[r][c];

            if (piece == ' ' || piece == 0)
                piece = '*';

            line[pos++] = piece;
            line[pos++] = ' ';
        }
        line[pos - 1] = '\0'; // end string
        ESP_LOGI(TAGMOVE, "%s", line);
    }

    // print a->h
    char col_labels[32];
    int pos = 0;
    pos += snprintf(col_labels + pos, sizeof(col_labels) - pos, "  ");
    for (int c = 0; c < 8; c++)
    {
        col_labels[pos++] = 'a' + c;
        col_labels[pos++] = ' ';
    }
    col_labels[pos - 1] = '\0';
    ESP_LOGI(TAGMOVE, "%s", col_labels);
}

void move_logic_task(void *params)
{
    move_t mv;

    while (1)
    {
        if (xQueueReceive(moveQueue, &mv, portMAX_DELAY))
        {
            ESP_LOGI(TAGMOVE, "%s%s %s %s",
                     mv.start, mv.end,
                     mv.isCapture ? "(capture)" : "",
                     mv.isCastle ? "(castling)" : "");
        }
    }
}