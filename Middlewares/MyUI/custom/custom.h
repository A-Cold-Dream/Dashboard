/*
* Copyright 2026 NXP
* NXP Proprietary. This software is owned or controlled by NXP and may only be used strictly in
* accordance with the applicable license terms. By expressly accepting such terms or by downloading, installing,
* activating and/or otherwise using the software, you are agreeing that you have read, and that you agree to
* comply with and are bound by, such license terms.  If you do not agree to be bound by the applicable license
* terms, then you may not retain, install, activate or otherwise use the software.
*/

#ifndef CUSTOM_H
#define CUSTOM_H
#ifdef __cplusplus
extern "C" {
#endif

#include "../generated/gui_guider.h"

void custom_init(gg_ui_t *ui);
/* 根据摇杆目标转速和制动开度更新模拟车速。 */
float custom_speed_step(float speed_kmh, uint32_t elapsed_ms);
/* 保留小数车速，让表针在相邻刻度间平滑转动。 */
void custom_set_speed(gg_ui_t *ui, float speed_kmh);
/* 将滤波后的 ADC 计数换算为电压，在 TRIP 位置显示。 */
void custom_set_trip(gg_ui_t *ui, float adc_value);
void custom_set_keys(gg_ui_t *ui, uint32_t keys, uint32_t leds);

#ifdef __cplusplus
}
#endif
#endif /* CUSTOM_H */
