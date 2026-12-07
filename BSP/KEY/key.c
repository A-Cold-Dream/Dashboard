#include "key.h"

typedef struct{
    GPIO_TypeDef *GPIOx;
    uint16_t pin;
    key_state_t state;
    TickType_t TimeEnter;
    uint8_t LongPress;
} key_t;

static key_t keys[KEY_NUM] = {
    [KEY_1] = {.GPIOx = GPIOE, .pin = GPIO_PIN_3},
    [KEY_2] = {.GPIOx = GPIOC, .pin = GPIO_PIN_13}
};

GPIO_PinState key_read_level(key_id_t id)
{
    return HAL_GPIO_ReadPin(keys[id].GPIOx, keys[id].pin);
}

key_event_t key_scan(key_id_t id)
{
    key_t *key = &keys[id];
    TickType_t now = xTaskGetTickCount();
    uint8_t key_low = (key_read_level(id) == GPIO_PIN_RESET);
    key_event_t event = {.id = id, .action = KEY_EVT_NONE};

    switch (key->state) {
    case KEY_IDLE:
        if(key_low){
            key->state = KEY_DEBOUNCE_DOWN;
            key->TimeEnter = now;
        }
    break;
    case KEY_DEBOUNCE_DOWN:
        if((now - key->TimeEnter) >= pdMS_TO_TICKS(KEY_DEBOUNCE_MS)){
            if(key_low){
                key->state = KEY_PRESSED;
                key->LongPress = 0;
            }
            else {
                key->state = KEY_IDLE;
            }
        }
    break;
    case KEY_PRESSED:
        if(!key_low){
            key->state = KEY_DEBOUNCE_UP;
            key->TimeEnter = now;
        }
        else if (!key->LongPress && (now - key->TimeEnter) >= pdMS_TO_TICKS(KEY_LONG_MS)) {
            event.action = KEY_EVT_LONG;
            key->LongPress = 1;
        }
    break;
    case KEY_DEBOUNCE_UP:
        if((now - key->TimeEnter) >= pdMS_TO_TICKS(KEY_DEBOUNCE_MS)){
            if(key_low){
                key->state = KEY_PRESSED;
                key->TimeEnter = now;
            }
            else {
                key->state = KEY_IDLE;
                if(!key->LongPress)
                    event.action = KEY_EVT_SHORT;
            }
        }
    break;
    }
    return event;
}
