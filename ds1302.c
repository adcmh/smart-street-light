#include "ds1302.h"

static void DS1302_WriteByte(uint8_t dat)
{
    uint8_t i;
    for (i = 0; i < 8; i++) {
        if (dat & 0x01)
            DS1302_IO_H();
        else
            DS1302_IO_L();
        Delay_us(2);
        DS1302_CLK_H();
        Delay_us(2);
        DS1302_CLK_L();
        dat >>= 1;
    }
}

static uint8_t DS1302_ReadByte(void)
{
    uint8_t i, dat = 0;
    GPIO_InitTypeDef gpio;

    /* 切换 IO 为输入模式（内部上拉），让 DS1302 驱动总线 */
    gpio.GPIO_Pin  = DS1302_IO_PIN;
    gpio.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_Init(DS1302_PORT, &gpio);

    for (i = 0; i < 8; i++) {
        dat >>= 1;
        if (DS1302_IO_RD())
            dat |= 0x80;
        DS1302_CLK_H();
        Delay_us(2);
        DS1302_CLK_L();
    }

    /* 切回推挽输出，准备下一次写 */
    gpio.GPIO_Pin   = DS1302_IO_PIN;
    gpio.GPIO_Mode  = GPIO_Mode_Out_PP;
    gpio.GPIO_Speed = GPIO_Speed_10MHz;
    GPIO_Init(DS1302_PORT, &gpio);

    return dat;
}

static void DS1302_WriteReg(uint8_t addr, uint8_t dat)
{
    DS1302_CE_L();
    DS1302_CLK_L();
    Delay_us(2);
    DS1302_CE_H();
    Delay_us(2);
    DS1302_WriteByte(addr);
    DS1302_WriteByte(dat);
    DS1302_CE_L();
}

static uint8_t DS1302_ReadReg(uint8_t addr)
{
    uint8_t dat;
    DS1302_CE_L();
    DS1302_CLK_L();
    Delay_us(2);
    DS1302_CE_H();
    Delay_us(2);
    DS1302_WriteByte(addr | 0x01);  /* read command */
    dat = DS1302_ReadByte();
    DS1302_CE_L();
    return dat;
}

/* BCD to decimal */
static uint8_t BCD2Dec(uint8_t bcd)
{
    return ((bcd >> 4) * 10) + (bcd & 0x0F);
}

/* decimal to BCD */
static uint8_t Dec2BCD(uint8_t dec)
{
    return ((dec / 10) << 4) | (dec % 10);
}

void DS1302_Init(void)
{
    GPIO_InitTypeDef gpio;
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);

    gpio.GPIO_Pin   = DS1302_CE_PIN | DS1302_IO_PIN | DS1302_CLK_PIN;
    gpio.GPIO_Mode  = GPIO_Mode_Out_PP;
    gpio.GPIO_Speed = GPIO_Speed_10MHz;
    GPIO_Init(DS1302_PORT, &gpio);

    DS1302_CE_L();
    DS1302_CLK_L();

    /* disable write protect, disable trickle charge */
    DS1302_WriteReg(0x8E, 0x00);
    DS1302_WriteReg(0x90, 0x00);
}

void DS1302_WriteTime(ds1302_time_t *t)
{
    DS1302_WriteReg(0x8E, 0x00);  /* write protect off */

    DS1302_WriteReg(0x80, Dec2BCD(t->sec)  & 0x7F);
    DS1302_WriteReg(0x82, Dec2BCD(t->min)  & 0x7F);
    DS1302_WriteReg(0x84, Dec2BCD(t->hour) & 0x3F);  /* 24-hour mode */
    DS1302_WriteReg(0x86, Dec2BCD(t->day)  & 0x3F);
    DS1302_WriteReg(0x88, Dec2BCD(t->month) & 0x1F);
    DS1302_WriteReg(0x8A, Dec2BCD(t->week) & 0x07);
    DS1302_WriteReg(0x8C, Dec2BCD(t->year) & 0xFF);

    DS1302_WriteReg(0x8E, 0x80);  /* write protect on */
}

void DS1302_ReadTime(ds1302_time_t *t)
{
    t->sec   = BCD2Dec(DS1302_ReadReg(0x81) & 0x7F);
    t->min   = BCD2Dec(DS1302_ReadReg(0x83) & 0x7F);
    t->hour  = BCD2Dec(DS1302_ReadReg(0x85) & 0x3F);
    t->day   = BCD2Dec(DS1302_ReadReg(0x87) & 0x3F);
    t->month = BCD2Dec(DS1302_ReadReg(0x89) & 0x1F);
    t->week  = BCD2Dec(DS1302_ReadReg(0x8B) & 0x07);
    t->year  = BCD2Dec(DS1302_ReadReg(0x8D));
}
