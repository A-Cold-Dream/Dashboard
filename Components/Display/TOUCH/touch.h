#ifndef H757_TOUCH_H
#define H757_TOUCH_H

#include "stm32h7xx_hal.h"

#ifdef __cplusplus
extern "C" {
#endif

#define TOUCH_MAX_POINTS 2U

typedef struct {
  uint16_t x;
  uint16_t y;
  uint8_t id;
} TouchPoint;

typedef struct {
  uint8_t count;
  TouchPoint points[TOUCH_MAX_POINTS];
} TouchReport;

/* Call after LCD_Init powers the shared 3.3 V rail and I2C2 is initialized. */
void Touch_Init(void);
/* Landscape coordinates (0..319, 0..239). Zero points on release or bus error.
 * Check the return value to distinguish them. Only points below count are valid. */
HAL_StatusTypeDef Touch_Read(TouchReport *report);

#ifdef __cplusplus
}
#endif
#endif
