#ifndef __KEY_H
#define __KEY_H

#include "sys.h"

/* PA3=MODE, PA4=FORCE_ON, PA5=FORCE_OFF */
#define KEY_PORT    GPIOA
#define KEY_MODE    GPIO_Pin_3
#define KEY_ON      GPIO_Pin_4
#define KEY_OFF     GPIO_Pin_5

#define KEY_NONE    0
#define KEY1_PRESS  1
#define KEY2_PRESS  2
#define KEY3_PRESS  3

void KEY_Init(void);
uint8_t KEY_Scan(void);

#endif
