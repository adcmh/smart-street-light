#include "key.h"

void KEY_Init(void)
{
    GPIO_InitTypeDef gpio;
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);

    gpio.GPIO_Pin  = KEY_MODE | KEY_ON | KEY_OFF;
    gpio.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_Init(KEY_PORT, &gpio);
}

uint8_t KEY_Scan(void)
{
    static uint8_t key_up = 1;
    if (key_up && (GPIO_ReadInputDataBit(KEY_PORT, KEY_MODE) == 0 ||
                   GPIO_ReadInputDataBit(KEY_PORT, KEY_ON)   == 0 ||
                   GPIO_ReadInputDataBit(KEY_PORT, KEY_OFF)  == 0)) {
        Delay_ms(10);
        key_up = 0;
        if (GPIO_ReadInputDataBit(KEY_PORT, KEY_MODE) == 0) return KEY1_PRESS;
        if (GPIO_ReadInputDataBit(KEY_PORT, KEY_ON)   == 0) return KEY2_PRESS;
        if (GPIO_ReadInputDataBit(KEY_PORT, KEY_OFF)  == 0) return KEY3_PRESS;
    } else if (GPIO_ReadInputDataBit(KEY_PORT, KEY_MODE) != 0 &&
               GPIO_ReadInputDataBit(KEY_PORT, KEY_ON)   != 0 &&
               GPIO_ReadInputDataBit(KEY_PORT, KEY_OFF)  != 0) {
        key_up = 1;
    }
    return KEY_NONE;
}
