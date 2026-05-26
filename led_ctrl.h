#ifndef __LED_CTRL_H
#define __LED_CTRL_H

#include "sys.h"

/* PA7 = TIM3_CH2 PWM output */
#define LED_PORT   GPIOA
#define LED_PIN    GPIO_Pin_7

/* brightness levels: 0=OFF, 1=LOW, 2=MID, 3=HIGH */
void LED_Init(void);
void LED_SetLevel(uint8_t level);

#endif
