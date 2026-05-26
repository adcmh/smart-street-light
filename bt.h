#ifndef __BT_H
#define __BT_H
#include "sys.h"

/* HC-05 蓝牙模块 — USART1 (PA9=TX, PA10=RX), 9600 bps */
/* 手机 APP 发送单字符命令：
   '1'=开灯(HIGH)  '2'=MID  '3'=LOW  '0'=关灯
   'S'=查询状态     'T'=切换自动/手动  */

void BT_Init(void);
void BT_SendStr(const char *str);
/* 返回最近收到的命令字符，无命令返回 0 */
char BT_GetCmd(void);

#endif
