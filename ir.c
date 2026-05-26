#include "ir.h"

static volatile uint8_t g_ir_flag = 0;

void IR_Init(void)
{
    GPIO_InitTypeDef gpio;
    EXTI_InitTypeDef exti;
    NVIC_InitTypeDef nvic;

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB | RCC_APB2Periph_AFIO, ENABLE);

    /* PB0 上拉输入，空闲时读 1 */
    gpio.GPIO_Pin  = IR_PIN;
    gpio.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_Init(IR_PORT, &gpio);

    /* EXTI0 映射到 PB0 */
    GPIO_EXTILineConfig(GPIO_PortSourceGPIOB, GPIO_PinSource0);

    exti.EXTI_Line      = EXTI_Line0;
    exti.EXTI_Mode      = EXTI_Mode_Interrupt;
    exti.EXTI_Trigger   = EXTI_Trigger_Falling;  /* 下降沿触发（收到信号） */
    exti.EXTI_LineCmd   = ENABLE;
    EXTI_Init(&exti);

    nvic.NVIC_IRQChannel                   = EXTI0_IRQn;
    nvic.NVIC_IRQChannelPreemptionPriority = 1;
    nvic.NVIC_IRQChannelSubPriority        = 0;
    nvic.NVIC_IRQChannelCmd                = ENABLE;
    NVIC_Init(&nvic);
}

uint8_t IR_Detected(void)
{
    uint8_t ret = g_ir_flag;
    g_ir_flag = 0;
    /* TCRT5000: DO=LOW 表示检测到物体，直接读引脚电平 */
    if (GPIO_ReadInputDataBit(IR_PORT, IR_PIN) == Bit_RESET)
        ret = 1;
    return ret;
}

void EXTI0_IRQHandler(void)
{
    if (EXTI_GetITStatus(EXTI_Line0) != RESET) {
        g_ir_flag = 1;
        EXTI_ClearITPendingBit(EXTI_Line0);
    }
}
