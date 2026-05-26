#include "led_ctrl.h"

void LED_Init(void)
{
    GPIO_InitTypeDef gpio;
    TIM_TimeBaseInitTypeDef tim;
    TIM_OCInitTypeDef oc;

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA | RCC_APB2Periph_AFIO, ENABLE);
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM3, ENABLE);

    gpio.GPIO_Pin   = LED_PIN;
    gpio.GPIO_Mode  = GPIO_Mode_AF_PP;
    gpio.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(LED_PORT, &gpio);

    /* TIM3: 72MHz / 720 = 100kHz, ARR=1000 → ~100Hz PWM */
    tim.TIM_Prescaler         = 720 - 1;
    tim.TIM_Period            = 1000 - 1;
    tim.TIM_ClockDivision     = 0;
    tim.TIM_CounterMode       = TIM_CounterMode_Up;
    TIM_TimeBaseInit(TIM3, &tim);

    oc.TIM_OCMode      = TIM_OCMode_PWM1;
    oc.TIM_OutputState = TIM_OutputState_Enable;
    oc.TIM_Pulse       = 0;
    oc.TIM_OCPolarity  = TIM_OCPolarity_High;
    TIM_OC2Init(TIM3, &oc);

    TIM_Cmd(TIM3, ENABLE);
}

void LED_SetLevel(uint8_t level)
{
    uint16_t duty;
    switch (level) {
        case 1:  duty = 200;  break;   /* LOW   20% */
        case 2:  duty = 500;  break;   /* MID   50% */
        case 3:  duty = 1000; break;   /* HIGH 100% */
        default: duty = 0;    break;   /* OFF    0% */
    }
    TIM_SetCompare2(TIM3, duty);
}
