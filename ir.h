#ifndef __IR_H
#define __IR_H
#include "sys.h"

/* PB0 = 红外接收头信号输出（VS1838B，空闲高电平，收到信号拉低） */
#define IR_PORT   GPIOB
#define IR_PIN    GPIO_Pin_0

void IR_Init(void);
/* 返回 1 表示检测到红外信号（有人经过），主循环调用后自动清零 */
uint8_t IR_Detected(void);

#endif
