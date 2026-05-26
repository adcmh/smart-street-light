#ifndef __BH1750_H
#define __BH1750_H

#include "software_i2c.h"

#define BH1750_ADDR     0x46
#define BH1750_POWER_ON 0x01
#define BH1750_RESET    0x07
#define BH1750_CONT_H   0x10
#define BH1750_CONT_H2  0x11
#define BH1750_CONT_L   0x13

void BH1750_Init(void);
uint16_t BH1750_ReadLux(void);

#endif
