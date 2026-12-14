#ifndef __ADC_APP_H
#define __ADC_APP_H

#include "main.h"
#include "adc.h"

#define ADC_SAMPLE_COUNT 30U

extern uint32_t dma_buff[ADC_SAMPLE_COUNT];
extern float adc_value;//滤波后的 ADC 计数，范围 0～65535

void adc_proc(void);

#endif
