#ifndef H757_LCD_H
#define H757_LCD_H

#include "stm32h7xx_hal.h"

#ifdef __cplusplus
extern "C" {
#endif

#define LCD_WIDTH  320U
#define LCD_HEIGHT 240U

/* Landscape ST7789V on SPI4. Call after MX_GPIO_Init and MX_SPI4_Init.
 * Init powers the shared display/touch rail and leaves the backlight off.
 * Call the driver from a single owner (normally the CM7 GUI thread). */
HAL_StatusTypeDef LCD_Init(void);
void LCD_SetBacklight(uint8_t on);

/* Blocking write from a little-endian RGB565 buffer. stride_bytes includes
 * row padding. The source stays untouched and may be reused on return.
 * The entire rectangle must fit the display. MOSI transmits MSB first. */
HAL_StatusTypeDef LCD_WriteRGB565(uint16_t x, uint16_t y, uint16_t width,
                                 uint16_t height, const void *pixels,
                                 uint32_t stride_bytes);

/* DMA 发送连续的 RGB565 大端像素，LCD_WaitDMA 返回后才能复用缓冲区。 */
HAL_StatusTypeDef LCD_WritePixels_DMA(uint16_t x, uint16_t y, uint16_t width,
                                      uint16_t height, const uint8_t *pixels);
HAL_StatusTypeDef LCD_WaitDMA(void);

#ifdef __cplusplus
}
#endif
#endif
