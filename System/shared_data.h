#ifndef SHARED_DATA_H
#define SHARED_DATA_H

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

// 与 G4 速度环的指令限幅一致，转速只表示大小，方向由挡位决定。
#define TARGET_RPM_MAX  300U

// 两核共用同一份布局，每个成员占 4 字节。
typedef struct{
    uint32_t key_state; //消抖后的按键状态
    uint32_t turn_leds; //转向灯当前亮灭状态
    float adc_value;    //滤波后的 ADC 计数，负值表示还没有完整采样
    uint32_t target_rpm;//摇杆映射的目标转速，单位 rpm
    float brake;        //后拉制动开度，0～1，仅用于仪表模拟
} shared_data_t;

// CM7 唤醒 CM4 前初始化 SRAM4，运行时由 CM4 各任务更新自己的成员。
#define SHARED_DATA    (*(volatile shared_data_t *)D3_SRAM_BASE)

#endif
