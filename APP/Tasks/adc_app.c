#include "adc_app.h"
#include "shared_data.h"
#include <stdint.h>

#define ADC_CENTER      32768.0f  //摇杆回中约 1.65 V
#define ADC_DEAD_ZONE    2000.0f  //中心两侧各留约 0.10 V
#define ADC_FULL_TRAVEL 32000.0f  //两端预留少量余量，便于达到满行程

uint32_t dma_buff[ADC_SAMPLE_COUNT];
float adc_value;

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

void HAL_ADC_ConvHalfCpltCallback(ADC_HandleTypeDef *hadc)//前半组数据
{
    if (hadc == &hadc1)
        first_half_sum = adc_sum_half(dma_buff);
}

void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef *hadc)//将前半组数据与现在的数据进行加和
{
    if (hadc == &hadc1)
        adc_sum = first_half_sum + adc_sum_half(&dma_buff[ADC_SAMPLE_COUNT / 2U]);
}

static float FirstOrderLowPassFilter(float value)//一阶低通滤波
{
    const float a = 0.25f;//滤波系数
    static float last_value = -1.0f;

    //第一组均值直接作为初值，避免上电时从 0 缓慢爬升
    if(last_value < 0.0f)
        last_value = value;
    else
        last_value += a * (value - last_value);

    return last_value;
}

// D、R 挡前推加速，后拉制动。空挡或两个触点同时接通时清零。
static void joystick_proc(float value)
{
    uint32_t gear = SHARED_DATA.key_state & KEY_GEAR_MASK;
    float offset = value - ADC_CENTER;
    uint32_t target_rpm = 0;
    float brake = 0.0f;

    if(gear == KEY_DRIVE_DOWN || gear == KEY_REVERSE_DOWN)
    {
        if(offset > ADC_FULL_TRAVEL)
            offset = ADC_FULL_TRAVEL;
        else if(offset < -ADC_FULL_TRAVEL)
            offset = -ADC_FULL_TRAVEL;

        // 扣除中心死区，剩余行程线性映射到 0～100%。
        if(offset > ADC_DEAD_ZONE)
        {
            float throttle = (offset - ADC_DEAD_ZONE) / (ADC_FULL_TRAVEL - ADC_DEAD_ZONE);
            target_rpm = (uint32_t)(throttle * TARGET_RPM_MAX + 0.5f);
        }
        else if(offset < -ADC_DEAD_ZONE)
            brake = (-offset - ADC_DEAD_ZONE) / (ADC_FULL_TRAVEL - ADC_DEAD_ZONE);
    }

    SHARED_DATA.target_rpm = target_rpm;
    SHARED_DATA.brake = brake;
}

void adc_proc(void)
{
    // ADCTask 每 10 ms 取最近一整组数据，首组完成前不更新共享值。
    uint32_t sum = adc_sum;
    if (sum == UINT32_MAX)
        return;

    //先对 30 个采样点求均值，再做一阶低通，保留小数部分
    float average = (float)sum / ADC_SAMPLE_COUNT;
    adc_value = FirstOrderLowPassFilter(average);
    SHARED_DATA.adc_value = adc_value;
    joystick_proc(adc_value);
}
