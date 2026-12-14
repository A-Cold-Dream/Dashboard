#ifndef LV_PORT_H757_H
#define LV_PORT_H757_H

#include "stm32h7xx_hal.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Enable H757_USE_LVGL on CM7. Call once after CubeMX peripheral init. */
HAL_StatusTypeDef H757_LVGL_Init(void);
extern volatile uint32_t lcd_fps;

#ifdef __cplusplus
}
#endif
#endif
