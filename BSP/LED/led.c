#include "led.h"

//外接转向灯低电平点亮，板载蓝灯和绿灯低电平点亮
LED_t LED_port[LED_NUM] = {
    [LED_L]       = {.LED_Port = GPIOG, .LED_Pin = GPIO_PIN_13, .LED_Active = GPIO_PIN_RESET},
    [LED_R]       = {.LED_Port = GPIOG, .LED_Pin = GPIO_PIN_14, .LED_Active = GPIO_PIN_RESET},
    [LED_Drive]   = {.LED_Port = GPIOB, .LED_Pin = GPIO_PIN_1,  .LED_Active = GPIO_PIN_RESET},
    [LED_Reverse] = {.LED_Port = GPIOA, .LED_Pin = GPIO_PIN_3,  .LED_Active = GPIO_PIN_RESET}
};

void LED_init(void)
{
    for(led_id id = LED_L; id < LED_NUM; id++)
        LED_OFF(&LED_port[id]);
}

void LED_ON(LED_t *port)
{
    HAL_GPIO_WritePin(port ->LED_Port, port ->LED_Pin, port ->LED_Active);
    port ->LED_State = 1;
}

void LED_OFF(LED_t *port)
{
    GPIO_PinState level = (port ->LED_Active == GPIO_PIN_SET) ? GPIO_PIN_RESET : GPIO_PIN_SET;
    HAL_GPIO_WritePin(port ->LED_Port, port ->LED_Pin, level);
    port ->LED_State = 0;
}

void LED_Toggle(LED_t *port)
{
    if(port ->LED_State)
        LED_OFF(port);
    else
        LED_ON(port);
}
