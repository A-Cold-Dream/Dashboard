#include "adc_app.h"
#include "shared_adc.h"

uint32_t dma_buff[ADC_SAMPLE_COUNT];
float adc_value;
uint16_t adc_raw;

static uint32_t first_half_sum;
static volatile uint32_t adc_sum = UINT32_MAX;

// DMA 正在写另一半时，只累加刚填满的 15 个采样点。
static uint32_t adc_sum_half(const volatile uint32_t *samples)
{
    uint32_t sum = 0;
    for (uint32_t i = 0; i < ADC_SAMPLE_COUNT / 2U; i++)
    {
        sum += samples[i];
    }
    return sum;
}

void HAL_ADC_ConvHalfCpltCallback(ADC_HandleTypeDef *hadc)
{
    if (hadc == &hadc1)
        first_half_sum = adc_sum_half(dma_buff);
}

void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef *hadc)
{
    if (hadc == &hadc1)
        adc_sum = first_half_sum + adc_sum_half(&dma_buff[ADC_SAMPLE_COUNT / 2U]);
}

void adc_proc(void)
{
    // ADCTask 每 10 ms 取最近一整组数据，首组完成前不发布电压。
    uint32_t sum = adc_sum;
    if (sum == UINT32_MAX)
        return;

    // ADC1 为 16 位，按 3.3 V 参考电压换算后一次写入共享内存。
    adc_value = (float)sum * 3.3f / (ADC_SAMPLE_COUNT * 65535.0f);
    adc_raw = sum / ADC_SAMPLE_COUNT;
    SHARED_ADC_VALUE = adc_raw;
}
