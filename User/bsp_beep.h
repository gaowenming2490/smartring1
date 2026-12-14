#ifndef __BSP_BEEP_H
#define __BSP_BEEP_H

/*
 * bsp_beep.h —— 纯头文件模块（实现直接写在头文件内）
 * 蜂鸣器：PA8
 * 实测本板为「高电平响、低电平停」（上电拉高会响，复位浮空不响）。
 * 若换板后现象相反，把下面两行宏对调即可。
 * 对应的 bsp_beep.c 保留作备份，但未加入 Keil 工程编译。
 */
#include "stm32f10x.h"
#include "bsp_delay.h"      /* GetTick() */

#define BEEP_GPIO_PORT    GPIOA
#define BEEP_GPIO_CLK     RCC_APB2Periph_GPIOA
#define BEEP_GPIO_PIN     GPIO_Pin_8

#define BEEP_ON()         GPIO_SetBits(BEEP_GPIO_PORT, BEEP_GPIO_PIN)
#define BEEP_OFF()        GPIO_ResetBits(BEEP_GPIO_PORT, BEEP_GPIO_PIN)

/*
 * SOS 摩尔斯电码：... --- ...
 * 点=150ms，划=450ms（3 倍），符号间隔=150ms，字母间隔=450ms，一轮间隔=1050ms。
 * 数组按 "响时长, 静时长" 成对存放：偶数下标响，奇数下标静。
 */
#define SOS_DOT_MS        150U
#define SOS_DASH_MS       450U
#define SOS_GAP_MS        150U
#define SOS_LETTER_MS     450U
#define SOS_ROUND_MS     1050U

/* 函数原型（供本头文件内互相调用） */
void BEEP_On(void);
void BEEP_Off(void);

static const uint16_t s_beep_sos_seq[] =
{
    /* S: ... */
    SOS_DOT_MS,  SOS_GAP_MS,
    SOS_DOT_MS,  SOS_GAP_MS,
    SOS_DOT_MS,  SOS_LETTER_MS,

    /* O: --- */
    SOS_DASH_MS, SOS_GAP_MS,
    SOS_DASH_MS, SOS_GAP_MS,
    SOS_DASH_MS, SOS_LETTER_MS,

    /* S: ... */
    SOS_DOT_MS,  SOS_GAP_MS,
    SOS_DOT_MS,  SOS_GAP_MS,
    SOS_DOT_MS,  SOS_ROUND_MS
};

#define SOS_SEQ_LEN  ((uint8_t)(sizeof(s_beep_sos_seq) / sizeof(s_beep_sos_seq[0])))

static uint8_t  s_beep_active    = 0U;
static uint8_t  s_beep_index     = 0U;
static uint32_t s_beep_next_tick = 0U;

void BEEP_GPIO_Config(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_APB2PeriphClockCmd(BEEP_GPIO_CLK, ENABLE);

    /* 初始化前先把 ODR 置为「不响」电平，再初始化为推挽输出。
       这样上电/复位后 PA8 保持低电平，蜂鸣器不会自己响。 */
    BEEP_OFF();

    GPIO_InitStructure.GPIO_Pin   = BEEP_GPIO_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(BEEP_GPIO_PORT, &GPIO_InitStructure);

    s_beep_active = 0U;
    s_beep_index  = 0U;
    BEEP_Off();
}

void BEEP_On(void)
{
    BEEP_ON();
}

void BEEP_Off(void)
{
    BEEP_OFF();
}

void BEEP_SOS_Toggle(void)
{
    if (s_beep_active != 0U)
    {
        s_beep_active = 0U;
        s_beep_index  = 0U;
        BEEP_Off();
    }
    else
    {
        s_beep_index     = 0U;
        s_beep_next_tick = GetTick();
        s_beep_active    = 1U;
        BEEP_Off();
    }
}

void BEEP_SOS_Task(void)
{
    uint32_t now;
    uint16_t duration;

    if (s_beep_active == 0U)
    {
        return;
    }

    now = GetTick();

    /* 用有符号差值判断，兼容 SysTick 计数值回绕 */
    if ((int32_t)(now - s_beep_next_tick) >= 0)
    {
        duration = s_beep_sos_seq[s_beep_index];

        if ((s_beep_index & 1U) == 0U)
        {
            BEEP_On();          /* 响：点或划 */
        }
        else
        {
            BEEP_Off();         /* 静：符号间隔 / 字母间隔 / 一轮间隔 */
        }

        s_beep_next_tick = now + duration;

        s_beep_index++;
        if (s_beep_index >= SOS_SEQ_LEN)
        {
            s_beep_index = 0U;  /* 一轮 ... --- ... 播完，重新循环 */
        }
    }
}

#endif
