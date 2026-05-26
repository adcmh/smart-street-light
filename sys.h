#ifndef __SYS_H
#define __SYS_H

#include "stm32f10x.h"

void SysTick_Init(void);
uint32_t GetTicks(void);
void Delay_ms(uint32_t ms);
void Delay_us(uint32_t us);

#endif
