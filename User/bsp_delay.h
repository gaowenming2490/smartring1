#ifndef __BSP_DELAY_H
#define __BSP_DELAY_H

/*
 * bsp_delay.h —— 纯头文件模块（实现直接写在头文件内）
 * SysTick 提供 1ms 时基，供 LED 七色循环与 SOS 蜂鸣节拍使用。
 * 对应的 bsp_delay.c 保留作备份，但未加入 Keil 工程编译。
 */
#include "stm32f10x.h"

#define DELAY_SHORT       ((uint32_t)0xC0000)
#define DELAY_GAP         ((uint32_t)0x120000)
#define DELAY_LONG        ((uint32_t)0x240000)
#define DELAY_ROUND_END   ((uint32_t)0xB40000)

/* 函数原型（供本头文件内互相调用） */
void Delay_Init(void);
void Delay(__IO uint32_t nCount);
void Delay_ms(uint32_t ms);
uint32_t GetTick(void);

static volatile uint32_t s_delay_ticks = 0U;

/* SysTick 中断服务函数必须是全局符号，供启动文件向量表调用 */
void SysTick_Handler(void)
{
    s_delay_ticks++;
}

void Delay_Init(void)
{
    SysTick_Config(SystemCoreClock / 1000U);
}

uint32_t GetTick(void)
{
    return s_delay_ticks;
}

void Delay_ms(uint32_t ms)
{
    uint32_t start = s_delay_ticks;
    while ((s_delay_ticks - start) < ms)
    {
    }
}

void Delay(__IO uint32_t nCount)
{
    for (; nCount != 0; nCount--)
    {
    }
}

#endif
