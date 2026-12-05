#include "lv_port_h757.h"

#if defined(H757_USE_LVGL) && H757_USE_LVGL
#include "LCD.h"
#include "touch.h"
#include "lvgl.h"

#if LVGL_VERSION_MAJOR != 9
#error "This display/input port uses LVGL 9 APIs."
#endif
#if defined(LV_COLOR_16_SWAP) && LV_COLOR_16_SWAP
#error "Disable LV_COLOR_16_SWAP. LCD_WriteRGB565 handles the SPI byte order."
#endif

#define DRAW_ROWS 16U
static LV_ATTRIBUTE_MEM_ALIGN uint8_t draw_memory[
    LV_DRAW_BUF_SIZE(LCD_WIDTH, DRAW_ROWS, LV_COLOR_FORMAT_RGB565)];

static void DisplayFlush(lv_display_t *display, const lv_area_t *area, uint8_t *pixels)
{
  lv_draw_buf_t *buf = lv_display_get_buf_active(display);
  HAL_StatusTypeDef status = LCD_WriteRGB565(area->x1, area->y1,
      lv_area_get_width(area), lv_area_get_height(area), pixels, buf->header.stride);
  if (status != HAL_OK)
  {
    LV_LOG_ERROR("SPI4 display transfer failed (%d)", (int)status);
  }
  lv_display_flush_ready(display);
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
  void *aligned;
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
  aligned = lv_draw_buf_align(draw_memory, LV_COLOR_FORMAT_RGB565);
  lv_display_set_buffers(display, aligned, NULL,
      sizeof(draw_memory) - ((uint8_t *)aligned - draw_memory), LV_DISPLAY_RENDER_MODE_PARTIAL);
  lv_display_set_flush_cb(display, DisplayFlush);
  lv_indev_set_type(pointer, LV_INDEV_TYPE_POINTER);
  lv_indev_set_display(pointer, display);
  lv_indev_set_read_cb(pointer, PointerRead);
  LCD_SetBacklight(1U);
  return HAL_OK;
}
#endif
