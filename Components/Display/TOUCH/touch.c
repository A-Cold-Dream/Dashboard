#include "touch.h"
#include "i2c.h"

#define FT6336_ADDRESS (0x38U << 1)
#define FT6336_TD_STATUS 0x02U
#define FT6336_RAW_WIDTH  240U
#define FT6336_RAW_HEIGHT 320U

void Touch_Init(void)
{
  /* The adapter routes the host's PE5 (SPI4_MISO pad) to CTP reset. */
  HAL_GPIO_WritePin(GPIOE, GPIO_PIN_5, GPIO_PIN_RESET);
  HAL_Delay(20U);
  HAL_GPIO_WritePin(GPIOE, GPIO_PIN_5, GPIO_PIN_SET);
  HAL_Delay(300U);
}

HAL_StatusTypeDef Touch_Read(TouchReport *report)
{
  uint8_t raw[1U + 6U * TOUCH_MAX_POINTS];
  HAL_StatusTypeDef status;
  uint8_t count, i;

  if (report == NULL) return HAL_ERROR;
  report->count = 0U;
  status = HAL_I2C_Mem_Read(&hi2c2, FT6336_ADDRESS, FT6336_TD_STATUS,
                            I2C_MEMADD_SIZE_8BIT, raw, sizeof(raw), 25U);
  if (status != HAL_OK) return status;
  count = raw[0] & 0x0FU;
  if (count > TOUCH_MAX_POINTS) return HAL_ERROR;

  for (i = 0U; i < count; i++)
  {
    const uint8_t *p = &raw[1U + 6U * i];
    uint8_t event = p[0] >> 6;
    uint16_t raw_x = ((uint16_t)(p[0] & 0x0F) << 8) | p[1];
    uint16_t raw_y = ((uint16_t)(p[2] & 0x0F) << 8) | p[3];
    if ((event == 0U || event == 2U) &&
        raw_x < FT6336_RAW_WIDTH && raw_y < FT6336_RAW_HEIGHT)
    {
      TouchPoint *point = &report->points[report->count++];
      /* Invert the LCD's MADCTL MX | MV mapping from GRAM to panel. */
      point->x = raw_y;
      point->y = FT6336_RAW_WIDTH - 1U - raw_x;
      point->id = p[2] >> 4;
    }
  }
  return HAL_OK;
}
