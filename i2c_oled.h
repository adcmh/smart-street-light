#ifndef __I2C_OLED_H
#define __I2C_OLED_H

#include "sys.h"

#define I2C_OLED_SCL_PORT   GPIOB
#define I2C_OLED_SDA_PORT   GPIOB
#define I2C_OLED_SCL_PIN    GPIO_Pin_8
#define I2C_OLED_SDA_PIN    GPIO_Pin_9

#define I2C_OLED_SCL_H()    GPIO_SetBits(I2C_OLED_SCL_PORT, I2C_OLED_SCL_PIN)
#define I2C_OLED_SCL_L()    GPIO_ResetBits(I2C_OLED_SCL_PORT, I2C_OLED_SCL_PIN)
#define I2C_OLED_SDA_H()    GPIO_SetBits(I2C_OLED_SDA_PORT, I2C_OLED_SDA_PIN)
#define I2C_OLED_SDA_L()    GPIO_ResetBits(I2C_OLED_SDA_PORT, I2C_OLED_SDA_PIN)
#define I2C_OLED_SDA_READ() GPIO_ReadInputDataBit(I2C_OLED_SDA_PORT, I2C_OLED_SDA_PIN)

void I2C_OLED_Init(void);
void I2C_OLED_Start(void);
void I2C_OLED_Stop(void);
uint8_t I2C_OLED_WaitAck(void);
void I2C_OLED_SendAck(void);
void I2C_OLED_SendNack(void);
void I2C_OLED_WriteByte(uint8_t data);
uint8_t I2C_OLED_ReadByte(uint8_t ack);

#endif
