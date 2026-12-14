#include "lv_port_h757.h"

#if defined(H757_USE_LVGL) && H757_USE_LVGL
#include "LCD.h"
#include "touch.h"
#include "lvgl.h"

#if LVGL_VERSION_MAJOR != 9
#error "This display/input port uses LVGL 9 APIs."
#endif
#if defined(LV_COLOR_16_SWAP) && LV_COLOR_16_SWAP
#error "DisplayFlush already swaps RGB565 before SPI transmission."
#endif

#define DRAW_ROWS 12U
// 一块由 SPI4 DMA 发送，另一块交给 LVGL 绘制。两个缓冲都放在 AXI SRAM。
static uint8_t draw_memory[2][LCD_WIDTH * DRAW_ROWS * 2U]
    __attribute__((section(".lcd_dma"), aligned(32)));
_Static_assert(sizeof(draw_memory[0]) <= UINT16_MAX, "SPI4 DMA size exceeds 16 bits");
_Static_assert(LV_DRAW_BUF_STRIDE_ALIGN == 1, "SPI4 requires packed RGB565 rows");

// 调试时观察 lcd_fps，每秒统计一次实际有画面更新的帧数。
volatile uint32_t lcd_fps;
static uint32_t frame_count;
static uint32_t last_fps_tick;

static void UpdateFPS(lv_timer_t *timer)
{
  (void)timer;
  uint32_t now = HAL_GetTick();
  uint32_t elapsed = now - last_fps_tick;
  lcd_fps = (frame_count * 1000U + elapsed / 2U) / elapsed;
  frame_count = 0;
  last_fps_tick = now;
}

static void DisplayFlush(lv_display_t *display, const lv_area_t *area, uint8_t *pixels)
{
  uint16_t width = lv_area_get_width(area);
  uint16_t height = lv_area_get_height(area);
  // 只交换本次脏区域的字节序；局部缓冲下一轮由 LVGL 重绘。
  lv_draw_sw_rgb565_swap(pixels, (uint32_t)width * height);
  HAL_StatusTypeDef status = LCD_WritePixels_DMA(area->x1, area->y1, width, height, pixels);
  if (status != HAL_OK)
  {
    lv_display_flush_ready(display);
    LV_LOG_ERROR("SPI4 DMA start failed (%d)", (int)status);
  }
}

static void DisplayWait(lv_display_t *display)
{
  // LVGL 9 在等待回调返回后释放上一块，绘制下一块时无需等待 DMA。
  HAL_StatusTypeDef status = LCD_WaitDMA();
  if (status != HAL_OK)
  {
    LV_LOG_ERROR("SPI4 DMA failed (%d)", (int)status);
    return;
  }
  // 一帧可能分成多个区域和数据块，只在最后一块发送完成时计数。
  if (lv_display_flush_is_last(display)) frame_count++;
}

static void PointerRead(lv_indev_t *indev, lv_indev_data_t *data)
{
  static lv_point_t last_point;
  static int active_id = -1;
  TouchReport report;
  uint8_t i;
  (void)indev;

  data->point = last_point;
  data->state = LV_INDEV_STATE_RELEASED;
  if (Touch_Read(&report) == HAL_OK)
  {
    for (i = 0U; i < report.count; i++)
    {
      const TouchPoint *p = &report.points[i];
      if (active_id < 0 || active_id == p->id)
      {
        active_id = p->id;
        last_point.x = p->x;
        last_point.y = p->y;
        data->point = last_point;
        data->state = LV_INDEV_STATE_PRESSED;
        return;
      }
    }
  }
  /* Send one release before acquiring a different finger on the next poll. */
  active_id = -1;
}

HAL_StatusTypeDef H757_LVGL_Init(void)
{
  lv_display_t *display;
  lv_indev_t *pointer;
  HAL_StatusTypeDef status = LCD_Init();
  if (status != HAL_OK) return status;
  Touch_Init();
  lv_init();
  lv_tick_set_cb(HAL_GetTick);
  display = lv_display_create(LCD_WIDTH, LCD_HEIGHT);
  if (display == NULL) return HAL_ERROR;
  pointer = lv_indev_create();
  if (pointer == NULL)
  {
    lv_display_delete(display);
    return HAL_ERROR;
  }
  lv_display_set_color_format(display, LV_COLOR_FORMAT_RGB565);
  lv_display_set_buffers(display, draw_memory[0], draw_memory[1],
      sizeof(draw_memory[0]), LV_DISPLAY_RENDER_MODE_PARTIAL);
  lv_display_set_flush_cb(display, DisplayFlush);
  lv_display_set_flush_wait_cb(display, DisplayWait);
  last_fps_tick = HAL_GetTick();
  lv_timer_create(UpdateFPS, 1000U, NULL);
  lv_indev_set_type(pointer, LV_INDEV_TYPE_POINTER);
  lv_indev_set_display(pointer, display);
  lv_indev_set_read_cb(pointer, PointerRead);
  LCD_SetBacklight(1U);
  return HAL_OK;
}
#endif
