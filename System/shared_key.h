#ifndef SHARED_KEY_H
#define SHARED_KEY_H

#include "main.h"

// 按键字的低四位与 key_id 一一对应，1 表示消抖后按下。
#define KEY_DRIVE_DOWN    (1U << 0)
#define KEY_REVERSE_DOWN  (1U << 1)
#define KEY_RIGHT_DOWN    (1U << 2)
#define KEY_LEFT_DOWN     (1U << 3)
#define KEY_GEAR_MASK     (KEY_DRIVE_DOWN | KEY_REVERSE_DOWN)

#define TURN_RIGHT        (1U << 4)
#define TURN_LEFT         (1U << 5)
#define TURN_MASK         (TURN_RIGHT | TURN_LEFT)

// SRAM4 首字留给 ADC。KeyTask 发布按键状态，LedTask 发布实际亮灯方向。
#define SHARED_KEY_STATE  (*(volatile uint32_t *)(D3_SRAM_BASE + 4U))
#define SHARED_TURN_LEDS  (*(volatile uint32_t *)(D3_SRAM_BASE + 8U))

#endif
