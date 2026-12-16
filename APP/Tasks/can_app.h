#ifndef __CAN_APP_H
#define __CAN_APP_H

#include "can.h"
#include "cmsis_os.h"

#define CAN_TEST_ENABLE  0U  //本地摇杆测试时暂停 CAN，改为 1 恢复原收发测试
#define CAN_TX_ID     0x123U
#define CAN_RX_ID     0x124U

typedef struct{
    uint16_t target_rpm;//目标转速
    uint8_t gear;//挡位
    uint8_t count;//报文计数
} can_tx_t;//封装发送报文信息

typedef struct{
    int16_t actual_rpm;//实际转速
    uint16_t bus_voltage;//母线电压，单位 0.01 V
    uint32_t total_turns;//累计圈数
} can_rx_t;//封装接收报文信息

extern osMessageQueueId_t CanRxQueueHandle;

void can_proc(void);

#endif
