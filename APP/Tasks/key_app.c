#include "key_app.h"
#include "shared_data.h"

void key_proc(void)
{
    uint32_t state = 0;

    //扫描四路按键，按 KEY_D、KEY_R、KEY_Right、KEY_Left 的顺序保存到低四位
    for(key_id id = KEY_D; id < KEY_NUM; id++)
    {
        key_scan(id);
        if(KEY[id].status == KEY_PRESSED)
            state |= 1U << id;
    }
    SHARED_DATA.key_state = state;

    //队列复制事件发生时的整个 key_t，下一轮扫描不会改掉队列中的事件
    for(key_id id = KEY_D; id < KEY_NUM; id++)
    {
        if(KEY[id].event != KEY_EVENT_NONE)
            osMessageQueuePut(KeyQueueHandle, &KEY[id], 0, osWaitForever);
    }
}

