#ifndef __SYSTEM_INIT_H
#define __SYSTEM_INIT_H

#include "main.h"

// ADC 和 CAN 由 CM4 管理，CM7 只需要自己的初始化入口。
#if defined(CORE_CM4)
#include "adc_app.h"
#include "can_app.h"

void system_init_M4(void);
#elif defined(CORE_CM7)
void system_init_M7(void);
#endif

#endif
