#include "LCD.h"
#include "spi.h"

/* CL24CK1082-18A adapter on the board's 20-pin SPI connector. */
#define LCD_CS(state) HAL_GPIO_WritePin(GPIOE, GPIO_PIN_4, (state))
#define LCD_DC(state) HAL_GPIO_WritePin(GPIOC, GPIO_PIN_3, (state))
#define LCD_RST(state) HAL_GPIO_WritePin(GPIOH, GPIO_PIN_5, (state))

static volatile HAL_StatusTypeDef dma_status = HAL_OK;

/* Select the panel before sending the command. CS stays low until the caller
 * releases it, including across all pixel rows after RAMWR. */
static HAL_StatusTypeDef StartCommand(uint8_t command)
{
  HAL_StatusTypeDef status;
  LCD_DC(GPIO_PIN_RESET);
  LCD_CS(GPIO_PIN_RESET);
  status = HAL_SPI_Transmit(&hspi4, &command, 1U, 100U);
  LCD_DC(GPIO_PIN_SET);
  return status;
}

static HAL_StatusTypeDef WriteCommand(uint8_t command, const uint8_t *data, uint16_t size)
{
  HAL_StatusTypeDef status = StartCommand(command);
  if (status == HAL_OK && size != 0U)
  {
    status = HAL_SPI_Transmit(&hspi4, data, size, 100U);
  }
  LCD_CS(GPIO_PIN_SET);
  return status;
}

void LCD_SetBacklight(uint8_t on)
{
  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_0, on ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

HAL_StatusTypeDef LCD_Init(void)
{
  /* Manufacturer's ST7789V TN sequence after sleep-out. */
  static const struct {
    uint8_t command;
    uint8_t size;
    uint8_t data[14];
  } init[] = {
    {0x36, 1, {0x60}},  /* MADCTL: MX | MV, RGB; vendor's 90-degree landscape. */
    {0x3A, 1, {0x05}},  /* RGB565 */
    {0xB2, 5, {0x0C, 0x0C, 0x00, 0x33, 0x33}},
    {0xB7, 1, {0x35}},
    {0xBB, 1, {0x28}},
    {0xC0, 1, {0x2C}},
    {0xC2, 1, {0x01}},
    {0xC3, 1, {0x0B}},
    {0xC4, 1, {0x20}},
    {0xC6, 1, {0x0F}},
    {0xD0, 2, {0xA4, 0xA1}},
    {0xE0, 14, {0xD0, 0x01, 0x08, 0x0F, 0x11, 0x2A, 0x36,
                0x55, 0x44, 0x3A, 0x0B, 0x06, 0x11, 0x20}},
    {0xE1, 14, {0xD0, 0x02, 0x07, 0x0A, 0x0B, 0x18, 0x34,
                0x43, 0x4A, 0x2B, 0x1B, 0x1C, 0x22, 0x1F}},
    {0x29, 0, {0x00}}
  };
  uint32_t i;
  HAL_StatusTypeDef status;

  LCD_SetBacklight(0U);
  LCD_CS(GPIO_PIN_SET);
  LCD_RST(GPIO_PIN_RESET);
  HAL_GPIO_WritePin(GPIOI, GPIO_PIN_11, GPIO_PIN_SET);
  HAL_Delay(100U);
  LCD_RST(GPIO_PIN_SET);
  HAL_Delay(1U);
  LCD_RST(GPIO_PIN_RESET);
  HAL_Delay(10U);
  LCD_RST(GPIO_PIN_SET);
  HAL_Delay(120U);
  status = WriteCommand(0x11, NULL, 0U);
  if (status != HAL_OK) return status;
  HAL_Delay(120U);

  for (i = 0; i < sizeof(init) / sizeof(init[0]); i++)
  {
    status = WriteCommand(init[i].command, init[i].data, init[i].size);
    if (status != HAL_OK) return status;
  }
  return HAL_OK;
}

static HAL_StatusTypeDef SetRange(uint8_t command, uint16_t start, uint16_t length)
{
  uint16_t end = start + length - 1U;
  uint8_t data[] = {(uint8_t)(start >> 8), (uint8_t)start,
                    (uint8_t)(end >> 8), (uint8_t)end};
  return WriteCommand(command, data, sizeof(data));
}

static HAL_StatusTypeDef StartWindow(uint16_t x, uint16_t y, uint16_t width, uint16_t height)
{
  if (dma_status == HAL_BUSY) return HAL_BUSY;
  if (width == 0U || height == 0U || x >= LCD_WIDTH || y >= LCD_HEIGHT ||
      width > LCD_WIDTH - x || height > LCD_HEIGHT - y) return HAL_ERROR;

  HAL_StatusTypeDef status = SetRange(0x2A, x, width);
  if (status == HAL_OK) status = SetRange(0x2B, y, height);
  if (status == HAL_OK) status = StartCommand(0x2C);
  if (status != HAL_OK) LCD_CS(GPIO_PIN_SET);
  return status;
}

HAL_StatusTypeDef LCD_WritePixels_DMA(uint16_t x, uint16_t y, uint16_t width,
                                      uint16_t height, const uint8_t *pixels)
{
  uint32_t size = (uint32_t)width * height * 2U;
  if (pixels == NULL || size > UINT16_MAX) return HAL_ERROR;

  HAL_StatusTypeDef status = StartWindow(x, y, width, height);
  if (status != HAL_OK) return status;

  // 命令用轮询，整块像素只启动一次 DMA，发送结束前保持片选有效。
  dma_status = HAL_BUSY;
  __DSB();
  status = HAL_SPI_Transmit_DMA(&hspi4, pixels, (uint16_t)size);
  if (status != HAL_OK)
  {
    LCD_CS(GPIO_PIN_SET);
    dma_status = HAL_ERROR;
  }
  return status;
}

static void FinishDMA(HAL_StatusTypeDef status)
{
  LCD_CS(GPIO_PIN_SET);
  dma_status = status;
  __SEV();
}

void HAL_SPI_TxCpltCallback(SPI_HandleTypeDef *spi)
{
  // H7 在 SPI 的 EOT 中断中通知最后一位已发完。
  if (spi == &hspi4 && dma_status == HAL_BUSY) FinishDMA(HAL_OK);
}

void HAL_SPI_ErrorCallback(SPI_HandleTypeDef *spi)
{
  if (spi == &hspi4 && dma_status == HAL_BUSY) FinishDMA(HAL_ERROR);
}

HAL_StatusTypeDef LCD_WaitDMA(void)
{
  uint32_t start = HAL_GetTick();
  while (dma_status == HAL_BUSY)
  {
    // 一块 12 行数据在 15 MHz 下约需 4.1 ms，异常时避免卡住界面。
    if (HAL_GetTick() - start >= 50U)
    {
      HAL_SPI_Abort(&hspi4);
      FinishDMA(HAL_TIMEOUT);
      break;
    }
    __WFE();
  }
  return dma_status;
}

HAL_StatusTypeDef LCD_WriteRGB565(uint16_t x, uint16_t y, uint16_t width,
                                 uint16_t height, const void *pixels,
                                 uint32_t stride_bytes)
{
  static uint8_t wire_row[2U * LCD_WIDTH];
  const uint8_t *row = pixels;
  uint16_t row_bytes = width * 2U;
  uint16_t i, j;
  HAL_StatusTypeDef status;

  if (pixels == NULL || stride_bytes < row_bytes) return HAL_ERROR;

  status = StartWindow(x, y, width, height);
  if (status != HAL_OK) return status;
  for (i = 0U; i < height && status == HAL_OK; i++)
  {
    for (j = 0U; j < row_bytes; j += 2U)
    {
      wire_row[j] = row[j + 1U];
      wire_row[j + 1U] = row[j];
    }
    status = HAL_SPI_Transmit(&hspi4, wire_row, row_bytes, 100U);
    if (i + 1U < height) row += stride_bytes;
  }
  LCD_CS(GPIO_PIN_SET);
  return status;
}
