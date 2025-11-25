#ifndef SEND_TO_WEB_H
#define SEND_TO_WEB_H

#include "https.h"
#include "handlemove.h"
#include "smartconfig.h"
#include "boardControl.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "declare.h"

#define SEND_POST_BIT BIT3

extern void client_post_function(char *move);
extern void post_task(void *params);


#endif