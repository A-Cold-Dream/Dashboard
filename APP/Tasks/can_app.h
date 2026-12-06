#ifndef __CAN_APP_H
#define __CAN_APP_H

#include "main.h"
#include "fdcan.h"
#include "FreeRTOS.h"
#include "task.h"
#include "cmsis_os.h"

void FDCAN_Filter_Init(void);
void CAN_SendTestFrame(void);

#endif
