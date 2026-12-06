#include "can_app.h"
#include "fdcan.h"
#include "main.h"
#include "stm32h7xx_hal_def.h"
#include "stm32h7xx_hal_fdcan.h"

void FDCAN_Filter_Init(void)
{
    // 将 G4 的标准应答帧 0x124 放入接收 FIFO0。
    FDCAN_FilterTypeDef sFilterConfig = {0};
    sFilterConfig.FilterConfig = FDCAN_FILTER_TO_RXFIFO0;
    sFilterConfig.FilterType = FDCAN_FILTER_MASK;
    sFilterConfig.FilterID1 = 0x124;
    sFilterConfig.FilterID2 = 0x7FF;
    sFilterConfig.FilterIndex = 0;
    sFilterConfig.IdType = FDCAN_STANDARD_ID;

    if(HAL_FDCAN_ConfigFilter(&hfdcan1, &sFilterConfig) != HAL_OK)
        Error_Handler();
    if(HAL_FDCAN_ConfigGlobalFilter(&hfdcan1, FDCAN_REJECT, FDCAN_REJECT, FDCAN_REJECT_REMOTE, FDCAN_REJECT_REMOTE) != HAL_OK)
        Error_Handler();
    if(HAL_FDCAN_ActivateNotification(&hfdcan1, FDCAN_IT_RX_FIFO0_NEW_MESSAGE, 0) != HAL_OK)
        Error_Handler();
    if(HAL_FDCAN_Start(&hfdcan1) != HAL_OK)
        Error_Handler();
}

void CAN_SendTestFrame(void)
{
    static const uint8_t txData[4] = {0x01, 0x02, 0x03, 0x04};
    static const FDCAN_TxHeaderTypeDef txHeader = {
        .Identifier = 0x123,
        .IdType = FDCAN_STANDARD_ID,
        .TxFrameType = FDCAN_DATA_FRAME,
        .DataLength = FDCAN_DLC_BYTES_4,
        .ErrorStateIndicator = FDCAN_ESI_ACTIVE,
        .BitRateSwitch = FDCAN_BRS_OFF,
        .FDFormat = FDCAN_CLASSIC_CAN,
        .TxEventFifoControl = FDCAN_NO_TX_EVENTS
    };

    // 上一帧发出后，再把 4 字节测试数据写入发送 FIFO。
    if(HAL_FDCAN_GetTxFifoFreeLevel(&hfdcan1) == hfdcan1.Init.TxFifoQueueElmtsNbr)
        (void)HAL_FDCAN_AddMessageToTxFifoQ(&hfdcan1, &txHeader, txData);
}

void HAL_FDCAN_RxFifo0Callback(FDCAN_HandleTypeDef *hfdcan, uint32_t RxFifo0ITs)
{
    FDCAN_RxHeaderTypeDef rxHeader;
    uint8_t rxData[8];

    if(hfdcan != &hfdcan1 || (RxFifo0ITs & FDCAN_IT_RX_FIFO0_NEW_MESSAGE) == 0U)
        return;

    // 从 FIFO0 读出应答，收到 4 字节就拉低 PA3，点亮绿灯。
    while(HAL_FDCAN_GetRxFifoFillLevel(hfdcan, FDCAN_RX_FIFO0) > 0U)
    {
        if(HAL_FDCAN_GetRxMessage(hfdcan, FDCAN_RX_FIFO0, &rxHeader, rxData) != HAL_OK)
            return;
        if(rxHeader.DataLength == FDCAN_DLC_BYTES_4)
            HAL_GPIO_WritePin(GPIOA, GPIO_PIN_3, GPIO_PIN_RESET);
    }
}
