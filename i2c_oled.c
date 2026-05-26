#include "i2c_oled.h"

void I2C_OLED_Init(void)
{
    GPIO_InitTypeDef gpio;
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);

    gpio.GPIO_Pin  = I2C_OLED_SCL_PIN | I2C_OLED_SDA_PIN;
    gpio.GPIO_Mode = GPIO_Mode_Out_OD;
    gpio.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(I2C_OLED_SCL_PORT, &gpio);

    I2C_OLED_SCL_H();
    I2C_OLED_SDA_H();
}

static void I2C_OLED_Delay(void)
{
    Delay_us(5);
}

void I2C_OLED_Start(void)
{
    I2C_OLED_SDA_H();
    I2C_OLED_SCL_H();
    I2C_OLED_Delay();
    I2C_OLED_SDA_L();
    I2C_OLED_Delay();
    I2C_OLED_SCL_L();
}

void I2C_OLED_Stop(void)
{
    I2C_OLED_SDA_L();
    I2C_OLED_SCL_H();
    I2C_OLED_Delay();
    I2C_OLED_SDA_H();
    I2C_OLED_Delay();
}

uint8_t I2C_OLED_WaitAck(void)
{
    uint8_t ack;
    I2C_OLED_SDA_H();
    I2C_OLED_Delay();
    I2C_OLED_SCL_H();
    I2C_OLED_Delay();
    ack = I2C_OLED_SDA_READ();
    I2C_OLED_SCL_L();
    return ack;
}

void I2C_OLED_SendAck(void)
{
    I2C_OLED_SDA_L();
    I2C_OLED_Delay();
    I2C_OLED_SCL_H();
    I2C_OLED_Delay();
    I2C_OLED_SCL_L();
}

void I2C_OLED_SendNack(void)
{
    I2C_OLED_SDA_H();
    I2C_OLED_Delay();
    I2C_OLED_SCL_H();
    I2C_OLED_Delay();
    I2C_OLED_SCL_L();
}

void I2C_OLED_WriteByte(uint8_t data)
{
    uint8_t i;
    for (i = 0; i < 8; i++) {
        if (data & 0x80)
            I2C_OLED_SDA_H();
        else
            I2C_OLED_SDA_L();
        I2C_OLED_Delay();
        I2C_OLED_SCL_H();
        I2C_OLED_Delay();
        I2C_OLED_SCL_L();
        data <<= 1;
    }
}

uint8_t I2C_OLED_ReadByte(uint8_t ack)
{
    uint8_t i, data = 0;
    I2C_OLED_SDA_H();
    for (i = 0; i < 8; i++) {
        I2C_OLED_SCL_H();
        I2C_OLED_Delay();
        data <<= 1;
        if (I2C_OLED_SDA_READ())
            data |= 0x01;
        I2C_OLED_SCL_L();
        I2C_OLED_Delay();
    }
    if (ack)
        I2C_OLED_SendAck();
    else
        I2C_OLED_SendNack();
    return data;
}
