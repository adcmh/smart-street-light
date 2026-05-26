#include "sys.h"

static volatile uint32_t g_ticks = 0;

void SysTick_Init(void)
{
    SysTick_Config(SystemCoreClock / 1000);
    NVIC_SetPriority(SysTick_IRQn, 0);
}

void SysTick_Handler(void)
{
    g_ticks++;
}

uint32_t GetTicks(void)
{
    return g_ticks;
}

void Delay_ms(uint32_t ms)
{
    uint32_t start = g_ticks;
    while ((g_ticks - start) < ms);
}

void Delay_us(uint32_t us)
{
    uint32_t count = us * (SystemCoreClock / 1000000) / 5;
    while (count--) {
        __NOP();
    }
}
