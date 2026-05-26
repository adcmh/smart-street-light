#include "bh1750.h"

void BH1750_Init(void)
{
    I2C_Start();
    I2C_WriteByte(BH1750_ADDR);
    I2C_WaitAck();
    I2C_WriteByte(BH1750_POWER_ON);
    I2C_WaitAck();
    I2C_Stop();

    Delay_ms(10);

    I2C_Start();
    I2C_WriteByte(BH1750_ADDR);
    I2C_WaitAck();
    I2C_WriteByte(BH1750_CONT_H);
    I2C_WaitAck();
    I2C_Stop();
}

uint16_t BH1750_ReadLux(void)
{
    uint8_t hi, lo;
    uint16_t raw;
    I2C_Start();
    I2C_WriteByte(BH1750_ADDR | 0x01);
    I2C_WaitAck();
    hi = I2C_ReadByte(1);
    lo = I2C_ReadByte(0);
    I2C_Stop();

    raw = ((uint16_t)hi << 8) | lo;
    return (uint16_t)(raw / 1.2f);
}
