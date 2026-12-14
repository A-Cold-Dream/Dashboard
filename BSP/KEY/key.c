#include "key.h"

key_t KEY[KEY_NUM] = {
    [KEY_D]     = {.config = {KEY_D,     GPIOE, GPIO_PIN_3}},
    [KEY_R]     = {.config = {KEY_R,     GPIOC, GPIO_PIN_13}},
    [KEY_Right] = {.config = {KEY_Right, GPIOI, GPIO_PIN_14}},
    [KEY_Left]  = {.config = {KEY_Left,  GPIOI, GPIO_PIN_13}}
};//按键初始化

key_event key_scan(key_id id)
{
    key_t *key = &KEY[id];
    uint32_t now = HAL_GetTick();
    key_status sample = (HAL_GPIO_ReadPin(key ->config.GPIO, key ->config.PIN) == GPIO_PIN_RESET) ? KEY_PRESSED : KEY_RELEASED;

    //每个按键独立消抖，采样电平发生变化就重新计时
    key ->event = KEY_EVENT_NONE;
    if(key ->last_sample != sample)
    {
        key ->last_sample = sample;
        key ->change_time = now;
    }
    else if(key ->status != sample && now - key ->change_time >= KEY_DEBOUNCE_TIME)//没有变化就判断状态受否改变，稳定时间是否达到消抖时间
    {
        //稳定状态只在变化时更新一次，按住期间不重复产生按下事件
        key ->status = sample;
        if(key ->status == KEY_PRESSED)
        {
            key ->press_time = now;
            key ->event = KEY_EVENT_DOWN;
        }
        else
            key ->event = KEY_EVENT_UP;
    }
    return key ->event;
}
