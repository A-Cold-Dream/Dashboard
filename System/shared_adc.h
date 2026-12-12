#ifndef SHARED_ADC_H
#define SHARED_ADC_H

#include "main.h"

// 两核共用 SRAM4 的第一个 32 位字。启动后仅 CM4 写入，CM7 读取，单位为 V。
#define SHARED_ADC_VALUE (*(volatile float *)D3_SRAM_BASE)

#endif
