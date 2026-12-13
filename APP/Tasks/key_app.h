#ifndef KEY_APP_H
#define KEY_APP_H

#include "key.h"
#include "cmsis_os.h"

extern osMessageQueueId_t KeyQueueHandle;

void key_queue_init(void);
void key_proc(void);

#endif
