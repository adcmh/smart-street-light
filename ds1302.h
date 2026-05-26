#ifndef __DS1302_H
#define __DS1302_H

#include "sys.h"

/* PA0=CE, PA1=IO, PA2=SCLK */
#define DS1302_PORT     GPIOA
#define DS1302_CE_PIN   GPIO_Pin_0
#define DS1302_IO_PIN   GPIO_Pin_1
#define DS1302_CLK_PIN  GPIO_Pin_2

#define DS1302_CE_H()   GPIO_SetBits(DS1302_PORT, DS1302_CE_PIN)
#define DS1302_CE_L()   GPIO_ResetBits(DS1302_PORT, DS1302_CE_PIN)
#define DS1302_IO_H()   GPIO_SetBits(DS1302_PORT, DS1302_IO_PIN)
#define DS1302_IO_L()   GPIO_ResetBits(DS1302_PORT, DS1302_IO_PIN)
#define DS1302_CLK_H()  GPIO_SetBits(DS1302_PORT, DS1302_CLK_PIN)
#define DS1302_CLK_L()  GPIO_ResetBits(DS1302_PORT, DS1302_CLK_PIN)
#define DS1302_IO_RD()  GPIO_ReadInputDataBit(DS1302_PORT, DS1302_IO_PIN)

typedef struct {
    uint8_t sec;
    uint8_t min;
    uint8_t hour;
    uint8_t day;
    uint8_t month;
    uint8_t week;
    uint8_t year;
} ds1302_time_t;

void DS1302_Init(void);
void DS1302_WriteTime(ds1302_time_t *t);
void DS1302_ReadTime(ds1302_time_t *t);

#endif
