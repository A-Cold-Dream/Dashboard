#include "system_init.h"

#if defined(CORE_CM4)
void system_init_M4(void)
{
    // 先校准 PA7 的单端输入，再启动 ADC1 循环采集。
    if (HAL_ADCEx_Calibration_Start(&hadc1, ADC_CALIB_OFFSET, ADC_SINGLE_ENDED) != HAL_OK)
        Error_Handler();
    if (HAL_ADC_Start_DMA(&hadc1, dma_buff, ADC_SAMPLE_COUNT) != HAL_OK)
        Error_Handler();
}

#elif defined(CORE_CM7)
void system_init_M7(void)
{
    
}
#endif
