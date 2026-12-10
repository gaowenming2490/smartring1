#include "bsp_delay.h"

static volatile uint32_t s_ticks = 0U;

void SysTick_Handler(void)
{
    s_ticks++;
}

void Delay_Init(void)
{
    SysTick_Config(SystemCoreClock / 1000U);
}

uint32_t GetTick(void)
{
    return s_ticks;
}

void Delay_ms(uint32_t ms)
{
    uint32_t start = s_ticks;
    while ((s_ticks - start) < ms)
    {
    }
}

void Delay(__IO uint32_t nCount)
{
    for (; nCount != 0; nCount--)
    {
    }
}
