#include "pir.h"

void PIR_Init(void)
{
    GPIO_InitTypeDef gpio;
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);

    gpio.GPIO_Pin  = PIR_PIN;
    gpio.GPIO_Mode = GPIO_Mode_IPD;
    GPIO_Init(PIR_PORT, &gpio);
}
