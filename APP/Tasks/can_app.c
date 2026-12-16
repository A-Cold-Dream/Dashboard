#include "can_app.h"
#include "shared_data.h"
#include <string.h>

static volatile can_rx_t rx_frame;//最近一帧有效的电机反馈
static volatile uint32_t can_test_ok;//G4 固定测试应答次数
static volatile uint32_t can_rx_drop;//接收队列投递失败次数

// 0x123 依次发送目标转速低字节、高字节、挡位和报文计数。
static void can_pack(can_frame_t *frame, const can_tx_t *tx)
{
    frame->id = CAN_TX_ID;
    frame->len = 4U;
    frame->data[0] = (uint8_t)tx->target_rpm;
    frame->data[1] = (uint8_t)(tx->target_rpm >> 8);
    frame->data[2] = tx->gear;
    frame->data[3] = tx->count;
}

static void can_unpack(const can_frame_t *frame, volatile can_rx_t *rx)
{
    static const uint8_t test_ack[4] = {0xA0, 0xA1, 0xA2, 0xA3};
    if(frame->id != CAN_RX_ID)
        return;

    // 当前 G4 的 4 字节测试应答只计数，不覆盖 8 字节电机反馈。
    if(frame->len == sizeof(test_ack) && memcmp(frame->data, test_ack, sizeof(test_ack)) == 0)
    {
        can_test_ok++;
        return;
    }
    if(frame->len != 8U)
        return;

    // 小端序拼接，实际转速保留正负方向。
    rx->actual_rpm = (int16_t)((uint16_t)frame->data[0] | ((uint16_t)frame->data[1] << 8));
    rx->bus_voltage = (uint16_t)frame->data[2] | ((uint16_t)frame->data[3] << 8);
    rx->total_turns = (uint32_t)frame->data[4]
                    | ((uint32_t)frame->data[5] << 8)
                    | ((uint32_t)frame->data[6] << 16)
                    | ((uint32_t)frame->data[7] << 24);
}

void can_proc(void)
{
    static can_tx_t tx_frame = {0};
    can_frame_t frame = {0};

    // 发送摇杆映射的目标转速，方向由挡位表示。
    tx_frame.gear = (uint8_t)(SHARED_DATA.key_state & KEY_GEAR_MASK);
    if(tx_frame.gear == KEY_DRIVE_DOWN || tx_frame.gear == KEY_REVERSE_DOWN)
        tx_frame.target_rpm = (uint16_t)SHARED_DATA.target_rpm;
    else
        tx_frame.target_rpm = 0; //刚切到空挡或挡位异常时，不沿用上一轮 ADC 的转速

    can_pack(&frame, &tx_frame);
    if(CAN_Send(&frame) == HAL_OK)
        tx_frame.count++;

    // 队列传递整个 can_frame_t，取出后再解析为 can_rx_t。
    while(osMessageQueueGet(CanRxQueueHandle, &frame, NULL, 0) == osOK)
        can_unpack(&frame, &rx_frame);
}

void HAL_FDCAN_RxFifo0Callback(FDCAN_HandleTypeDef *hfdcan, uint32_t RxFifo0ITs)
{
    if(hfdcan != MyFDCAN || (RxFifo0ITs & FDCAN_IT_RX_FIFO0_NEW_MESSAGE) == 0U)
        return;

    // 单次中断最多处理一个 FIFO 的容量，跳过异常帧，中断内不阻塞。
    can_frame_t frame = {0};
    for(uint32_t i = 0; i < hfdcan->Init.RxFifo0ElmtsNbr; i++)
    {
        HAL_StatusTypeDef status = CAN_Receive(&frame);
        if(status == HAL_BUSY)
            break;
        if(status == HAL_OK && osMessageQueuePut(CanRxQueueHandle, &frame, 0, 0) != osOK)
            can_rx_drop++;
    }
}
