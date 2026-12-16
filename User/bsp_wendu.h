#ifndef __BSP_WENDU_H
#define __BSP_WENDU_H

/*
 * bsp_wendu.h —— DHT11 温湿度传感器驱动（纯头文件，实现写在头文件内）
 *
 * 参考资料：DHT11温湿度传感器说明书_奥松电子.pdf（2022-12 版）
 *   单总线协议：起始(主机拉低18~30ms) -> 响应(从机低83us+高87us) -> 40bit 数据(高位先传)
 *   数据格式：湿度整数[0] 湿度小数[1] 温度整数[2] 温度符号/小数[3] 校验[4]
 *             校验 = 前 4 字节之和；温度 Bit7=1 表示负温度
 *   通信间隔：>= 2s（说明书 5.1 / 5.3 节）
 *
 * 引脚：DHT11 的 SDA 接 PE6（按用户实际接线修改；宏定义在下方）
 *       若你的板子接在其他脚，只改下面 WENDU_GPIO_PORT / PIN / CLK 三个宏。
 *       DATA 脚建议外接 4.7kΩ 上拉到 3.3V（引线长时尤其需要）。
 *
 * us 级延时：使用 Cortex-M3 的 DWT 周期计数器（32 位、不受 SysTick 中断影响）。
 *           之前用 SysTick->VAL 的做法会与 1ms 时基中断冲突，已弃用。
 */

#include "stm32f10x.h"
#include "bsp_delay.h"     /* Delay_ms() + SysTick 1ms 时基 */

/* ===== 引脚配置（按你的板子修改这 3 行） ===== */
#define WENDU_GPIO_PORT      GPIOE
#define WENDU_GPIO_PIN       GPIO_Pin_6
#define WENDU_GPIO_CLK       RCC_APB2Periph_GPIOE

/* ===== 返回值 ===== */
#define WENDU_OK             0U
#define WENDU_ERR_NO_RESP    1U   /* 无响应 / 超时（细分阶段见 WENDU_GetFailStage） */
#define WENDU_ERR_CHECKSUM   2U   /* 校验失败 */

/* ===== 底层 IO 操作 ===== */
#define WENDU_LOW()          GPIO_ResetBits(WENDU_GPIO_PORT, WENDU_GPIO_PIN)
#define WENDU_HIGH()         GPIO_SetBits(WENDU_GPIO_PORT, WENDU_GPIO_PIN)
#define WENDU_READ()         GPIO_ReadInputDataBit(WENDU_GPIO_PORT, WENDU_GPIO_PIN)

/* ===== Cortex-M3 DWT 周期计数器寄存器（独立时钟，不受任何中断影响） ===== */
#define DWT_CTRL_REG        (*(volatile uint32_t *)0xE0001000U)
#define DWT_CYCCNT_REG      (*(volatile uint32_t *)0xE0001004U)
#define DEMCR_REG           (*(volatile uint32_t *)0xE000EDFCU)

/* 函数原型 */
void WENDU_Init(void);
uint8_t WENDU_Read(uint8_t data[5]);
uint8_t WENDU_GetFailStage(void);

/* 诊断：失败阶段（供串口打印）
 *   0=成功  1=等响应低超时  2=等响应高超时
 *   3=等数据位起始低超时   4=等数据位高超时  5=校验失败 */
static volatile uint8_t s_wendu_fail_stage = 0U;

/* us 级精确延时：DWT->CYCCNT 每核心时钟 +1，72MHz 下 1us = 72 周期。
 * 32 位无符号减法天然处理溢出，且不受 SysTick 中断抢占影响。 */
static void WENDU_Delay_us(uint32_t us)
{
    uint32_t ticks = us * (SystemCoreClock / 1000000U);
    uint32_t start = DWT_CYCCNT_REG;
    while ((DWT_CYCCNT_REG - start) < ticks)
    {
    }
}

/* 切换 GPIO 方向：is_input=1 -> 上拉输入(释放总线)；0 -> 推挽输出 */
static void WENDU_SetDirection(uint8_t is_input)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    GPIO_InitStructure.GPIO_Pin   = WENDU_GPIO_PIN;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitStructure.GPIO_Mode  = (is_input != 0U) ? GPIO_Mode_IPU : GPIO_Mode_Out_PP;
    GPIO_Init(WENDU_GPIO_PORT, &GPIO_InitStructure);
}

/* 等待总线电平变为 level(0/1)，返回 1=成功 0=超时 */
static uint8_t WENDU_WaitLevel(uint8_t level, uint32_t timeout)
{
    while (WENDU_READ() != level)
    {
        WENDU_Delay_us(1U);
        if (timeout-- == 0U)
        {
            return 0U;
        }
    }
    return 1U;
}

/* 读 1 字节（8bit，高位先传） */
static uint8_t WENDU_ReadByte(void)
{
    uint8_t i;
    uint8_t byte = 0U;

    for (i = 0U; i < 8U; i++)
    {
        /* 等数据位的低电平(50us)结束 -> 高电平开始 */
        if (WENDU_WaitLevel(1U, 1000U) == 0U)
        {
            s_wendu_fail_stage = 4U;
            return 0U;
        }
        /* 延时 40us 后采样：TH0≈24us(bit=0) / TH1≈71us(bit=1)，40us 处于分界中间 */
        WENDU_Delay_us(40U);
        byte <<= 1;
        if (WENDU_READ() != 0U)
        {
            byte |= 1U;
        }
        /* 等本 bit 高电平结束（变低），准备下一位 */
        if (WENDU_WaitLevel(0U, 1000U) == 0U)
        {
            s_wendu_fail_stage = 3U;
            return 0U;
        }
    }
    return byte;
}

void WENDU_Init(void)
{
    RCC_APB2PeriphClockCmd(WENDU_GPIO_CLK, ENABLE);
    WENDU_SetDirection(1U);     /* 空闲：上拉输入，总线保持高 */

    /* 使能 DWT 周期计数器：TRCENA(DEMCR bit24) + CYCCNTENA(DWT_CTRL bit0) */
    DEMCR_REG  |= (1UL << 24U);
    DWT_CYCCNT_REG = 0U;
    DWT_CTRL_REG   |= 1UL;
}

uint8_t WENDU_GetFailStage(void)
{
    return s_wendu_fail_stage;
}

/* 读一次温湿度；成功返回 WENDU_OK，data[0..4] 见文件头说明 */
uint8_t WENDU_Read(uint8_t data[5])
{
    uint8_t i;

    s_wendu_fail_stage = 0U;

    /* 1) 主机拉低 20ms 发起始信号（说明书 18~30ms） */
    WENDU_SetDirection(0U);
    WENDU_LOW();
    Delay_ms(20U);

    /* 2) 释放总线，切上拉输入，等 30us（Tgo 10~35us） */
    WENDU_HIGH();
    WENDU_SetDirection(1U);
    WENDU_Delay_us(30U);

    /* 3) 等响应：低 83us -> 高 87us */
    if (WENDU_WaitLevel(0U, 1000U) == 0U)
    {
        s_wendu_fail_stage = 1U;
        return WENDU_ERR_NO_RESP;
    }
    if (WENDU_WaitLevel(1U, 1000U) == 0U)
    {
        s_wendu_fail_stage = 2U;
        return WENDU_ERR_NO_RESP;
    }
    /* 4) 等响应高结束 -> 第一个数据位低电平开始 */
    if (WENDU_WaitLevel(0U, 1000U) == 0U)
    {
        s_wendu_fail_stage = 3U;
        return WENDU_ERR_NO_RESP;
    }

    /* 5) 读 40bit = 5 字节 */
    for (i = 0U; i < 5U; i++)
    {
        data[i] = WENDU_ReadByte();
    }

    /* 6) 校验和 */
    if ((uint8_t)(data[0U] + data[1U] + data[2U] + data[3U]) != data[4U])
    {
        s_wendu_fail_stage = 5U;
        return WENDU_ERR_CHECKSUM;
    }

    return WENDU_OK;
}

#endif
