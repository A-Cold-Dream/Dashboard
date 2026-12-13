#ifndef __ADC_APP_H
#define __ADC_APP_H

#include "main.h"
#include "adc.h"

#define ADC_SAMPLE_COUNT 30U

extern uint32_t dma_buff[ADC_SAMPLE_COUNT];
extern float adc_value;
extern uint16_t adc_raw;

void adc_proc(void);

#endif
