#ifndef __BSP_DELAY_H
#define __BSP_DELAY_H

/* ------------------------------------------------------------------
 * bsp_delay.h —— SysTick 1ms 时基（双模式）
 *
 * 裸机模式（默认）：
 *   SysTick 由本文件接管，提供 SysTick_Handler / GetTick / Delay_ms。
 * FreeRTOS 模式（工程 Define 加入 USE_FREERTOS）：
 *   SysTick 必须由 FreeRTOS 移植层接管，因此本文件不再定义
 *   SysTick_Handler；GetTick 改用 xTaskGetTickCount()，
 *   Delay_ms 用 DWT 周期计数器忙等（供 DHT11 起始信号使用）。
 * ------------------------------------------------------------------ */

#include "stm32f10x.h"

#ifdef USE_FREERTOS

#include "FreeRTOS.h"
#include "task.h"

/* Cortex-M3 DWT 周期计数器 */
#define BSP_DWT_CTRL_REG   ( *(volatile uint32_t *)0xE0001000U )
#define BSP_DWT_CYCCNT_REG ( *(volatile uint32_t *)0xE0001004U )
#define BSP_DEMCR_REG      ( *(volatile uint32_t *)0xE000EDFCU )

/* 忙等毫秒延时：不受调度器影响，适合单总线起始信号等严格时序 */
static void BSP_Delay_DWT_ms(uint32_t ms)
{
    uint32_t ticks = ms * (SystemCoreClock / 1000U);
    uint32_t start = BSP_DWT_CYCCNT_REG;
    while ((BSP_DWT_CYCCNT_REG - start) < ticks) {
    }
}

#define Delay_Init()   do { BSP_DEMCR_REG |= (1UL << 24U); \
                            BSP_DWT_CYCCNT_REG = 0U; \
                            BSP_DWT_CTRL_REG |= 1UL; } while (0)
#define Delay_ms(ms)   BSP_Delay_DWT_ms(ms)
#define GetTick()      xTaskGetTickCount()

/* 注意：USE_FREERTOS 下不定义 SysTick_Handler，
 * 它由 portable\RVDS\ARM_CM3\port.c 提供（映射到 SysTick_Handler）。 */

#else

/* ============ 原始裸机实现（保持行为不变） ============ */
#define DELAY_SHORT       ((uint32_t)0xC0000)
#define DELAY_GAP         ((uint32_t)0x120000)
#define DELAY_LONG        ((uint32_t)0x240000)
#define DELAY_ROUND_END   ((uint32_t)0xB40000)

void Delay_Init(void);
void Delay(__IO uint32_t nCount);
void Delay_ms(uint32_t ms);
uint32_t GetTick(void);

static volatile uint32_t s_delay_ticks = 0U;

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
    while ((s_delay_ticks - start) < ms) {
    }
}

void Delay(__IO uint32_t nCount)
{
    for (; nCount != 0; nCount--) {
    }
}

#endif /* USE_FREERTOS */

#endif /* __BSP_DELAY_H */
