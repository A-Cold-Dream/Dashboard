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

/*********************
 *      DEFINES
 *********************/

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
}

void custom_set_speed(gg_ui_t *ui, int16_t speed_kmh)
{
    /* 原图针尖朝右，零刻度在 140°，每 1 km/h 顺时针转 1.3°。 */
    lv_image_set_rotation(ui->home.Pointer, 1400 + 13 * speed_kmh);
}

