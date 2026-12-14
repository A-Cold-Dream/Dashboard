#ifndef SHARED_DATA_H
#define SHARED_DATA_H

#include "adc_app.h"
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

// 两核共用同一份布局，三个成员各占 4 字节。
typedef struct{
    uint32_t key_state; //消抖后的按键状态
    uint32_t turn_leds; //转向灯当前亮灭状态
    float adc_value;    //滤波后的 ADC 计数，负值表示还没有完整采样
} shared_data_t;

// CM7 唤醒 CM4 前初始化 SRAM4，运行时由 CM4 各任务更新自己的成员。
#define SHARED_DATA    (*(volatile shared_data_t *)D3_SRAM_BASE)

#endif
