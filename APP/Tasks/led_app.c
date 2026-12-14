#include "led_app.h"
#include "FreeRTOS.h"
#include "key_app.h"
#include "shared_data.h"

#define LED_BLINK_TIME    500U//闪烁时间间隔

static LED_t *turn_led;//当前选择的转向灯，NULL 表示关闭
static uint32_t last_tick;

static void gear_led_proc(void)
{
    //只接通一个触点时显示对应挡位，中位和两个触点同时接通时都熄灭
    uint32_t gear = SHARED_DATA.key_state & KEY_GEAR_MASK;
    LED_OFF(&LED_port[LED_Drive]);
    LED_OFF(&LED_port[LED_Reverse]);
    if(gear == KEY_DRIVE_DOWN)
        LED_ON(&LED_port[LED_Drive]);
    else if(gear == KEY_REVERSE_DOWN)
        LED_ON(&LED_port[LED_Reverse]);
}

static void turn_led_switch(LED_t *port, uint32_t now)
{
    //先关掉原方向，再按同侧取消，换侧立即点亮新方向
    if(turn_led != NULL)
        LED_OFF(turn_led);

    if(turn_led == port)//指针相同时被执行表示再次按下需要关闭
        turn_led = NULL;
    else//指针不同表示需要打开
    {
        turn_led = port;
        LED_ON(turn_led);
        last_tick = now;
    }
}

void led_proc(void)
{
    key_t key;
    uint32_t timeout = osWaitForever;
    uint32_t interval = pdMS_TO_TICKS(LED_BLINK_TIME);

    //没有转向时阻塞等按键，闪烁时只等待到下一次翻转
    if(turn_led != NULL)
    {
        uint32_t elapsed = osKernelGetTickCount() - last_tick;
        timeout = (elapsed < interval) ? interval - elapsed : 0;
    }

    osStatus_t result = osMessageQueueGet(KeyQueueHandle, &key, NULL, timeout);
    uint32_t now = osKernelGetTickCount();
    if(result == osOK)
    {
        key_id id = key.config.name;
        if(id == KEY_D || id == KEY_R)
            gear_led_proc();
        else if(key.event == KEY_EVENT_DOWN)
        {
            if(id == KEY_Left)
                turn_led_switch(&LED_port[LED_L], now);
            else if(id == KEY_Right)
                turn_led_switch(&LED_port[LED_R], now);
        }
    }

    //松开按键和改变挡位都不影响闪烁计时
    if(turn_led != NULL && now - last_tick >= interval)
    {
        LED_Toggle(turn_led);
        last_tick = now;
    }

    //M7 读取实际亮灭状态，仪表箭头与外部转向灯同步
    if(LED_port[LED_L].LED_State)
        SHARED_DATA.turn_leds = TURN_LEFT;
    else if(LED_port[LED_R].LED_State)
        SHARED_DATA.turn_leds = TURN_RIGHT;
    else
        SHARED_DATA.turn_leds = 0;
}
