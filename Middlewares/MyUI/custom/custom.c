/*
* Copyright 2026 NXP
* NXP Proprietary. This software is owned or controlled by NXP and may only be used strictly in
* accordance with the applicable license terms. By expressly accepting such terms or by downloading, installing,
* activating and/or otherwise using the software, you are agreeing that you have read, and that you agree to
* comply with and are bound by, such license terms.  If you do not agree to be bound by the applicable license
* terms, then you may not retain, install, activate or otherwise use the software.
*/


/*********************
 *      INCLUDES
 *********************/
#include <stdio.h>
#include "lvgl.h"
#include "custom.h"
#include "shared_data.h"
#include "lv_port_h757.h"
#include "src/widgets/label/lv_label.h"
/*********************
 *      DEFINES
 *********************/
#define SIM_SPEED_MAX  120.0f  //表针模拟范围，单位 km/h
#define SIM_ACCEL       60.0f  //每秒增加的车速
#define SIM_COAST       15.0f  //松开油门时每秒降低的车速
#define SIM_BRAKE       80.0f  //后拉到底时每秒降低的车速

/**********************
 *      TYPEDEFS
 **********************/

/**********************
 *  STATIC PROTOTYPES
 **********************/

/**********************
 *  STATIC VARIABLES
 **********************/

void custom_init(gg_ui_t *ui)
{
    /* 将指针图片的轴心 (8, 8) 对准表盘中心 (160, 120)。 */
    lv_obj_set_pos(ui->home.Pointer, 152, 112);
    lv_image_set_pivot(ui->home.Pointer, 8, 8);

    /* 原 TRIP 字体没有小数点，使用 LVGL 内置的 14 号字体。 */
    lv_obj_set_style_text_font(ui->home.TRIP, &lv_font_montserrat_14, LV_PART_MAIN);
}

float custom_speed_step(float speed_kmh, uint32_t elapsed_ms)
{
    uint32_t gear = SHARED_DATA.key_state & KEY_GEAR_MASK;
    if(gear != KEY_DRIVE_DOWN && gear != KEY_REVERSE_DOWN)
        return 0.0f;

    // 仅模拟表盘刻度，D、R 都显示速度大小。松油门时只让表针滑行。
    float target = SHARED_DATA.target_rpm * (SIM_SPEED_MAX / TARGET_RPM_MAX);
    float dt = elapsed_ms * 0.001f;
    if(speed_kmh < target)
    {
        speed_kmh += SIM_ACCEL * dt;
        return speed_kmh > target ? target : speed_kmh;
    }

    float decel = SIM_COAST + (SIM_BRAKE - SIM_COAST) * SHARED_DATA.brake;
    speed_kmh -= decel * dt;
    return speed_kmh < target ? target : speed_kmh;
}

void custom_set_speed(gg_ui_t *ui, float speed_kmh)
{
    /* 原图针尖朝右，零刻度在 140°，每 1 km/h 顺时针转 1.3°。 */
    lv_image_set_rotation(ui->home.Pointer, 1400 + (int32_t)(13.0f * speed_kmh + 0.5f));
}

void custom_set_trip(gg_ui_t *ui, float adc_value)
{
    // 摇杆电压不变时表针仍可能在滑行，帧率单独判断是否更新。
    static uint32_t last_fps = UINT32_MAX;
    uint32_t fps = lcd_fps;
    if(fps != last_fps)
    {
        last_fps = fps;
        lv_label_set_text_fmt(ui->home.POWER, "%2u fps", (unsigned int)fps);
    }

    /* 只在显示值变化时重绘 TRIP。 */
    static int last_centivolts = -2;
    int centivolts = adc_value < 0.0f ? -1 : (int)(adc_value / 65535.0f * 330.0f + 0.5f);
    if (centivolts == last_centivolts) return;
    last_centivolts = centivolts;
    if (centivolts < 0)
    {
        lv_label_set_text(ui->home.TRIP, "--.-- V");
        return;
    }

    lv_label_set_text_fmt(ui->home.TRIP, "%u.%02u V", centivolts / 100U, centivolts % 100U);
}

void custom_set_keys(gg_ui_t *ui, uint32_t keys, uint32_t leds)
{
    static uint32_t last_gear = UINT32_MAX;
    static uint32_t last_leds = UINT32_MAX;
    uint32_t gear = keys & KEY_GEAR_MASK;

    // 仅在挡位变化时更新文字，中位或两个触点同时接通显示 N。
    if(gear != last_gear)
    {
        last_gear = gear;
        if(gear == KEY_DRIVE_DOWN)
            lv_label_set_text_static(ui->home.Gear, "D");
        else if(gear == KEY_REVERSE_DOWN)
            lv_label_set_text_static(ui->home.Gear, "R");
        else
            lv_label_set_text_static(ui->home.Gear, "N");
    }

    // 箭头跟随实体灯的亮灭，闪烁时间统一由 CM4 控制。
    if(leds != last_leds)
    {
        last_leds = leds;
        lv_obj_set_flag(ui->home.Left_Turn_Signa, LV_OBJ_FLAG_HIDDEN, (leds & TURN_LEFT) == 0);
        lv_obj_set_flag(ui->home.Right_Turn_Signal, LV_OBJ_FLAG_HIDDEN, (leds & TURN_RIGHT) == 0);
    }
}

