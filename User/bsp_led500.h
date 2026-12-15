#ifndef __BSP_LED500_H
#define __BSP_LED500_H

/*
 * bsp_led500.h —— 纯头文件模块（实现直接写在头文件内）【本次新建，不覆盖 bsp_led.h】
 * RGB 灯：R=PB5，G=PB0，B=PB1，低电平亮
 * 与 bsp_led.h 的区别：七色灯每色由 SysTick 精准计时 500ms（bsp_led.h 仍为 150ms）。
 * 仅供 main_04.c 使用；本模块函数与 bsp_led.h 同名，两个头文件不要同时 include。
 */
#include "stm32f10x.h"
#include "bsp_delay.h"      /* GetTick() */

#define LED500_R_GPIO_PORT    GPIOB
#define LED500_R_GPIO_CLK     RCC_APB2Periph_GPIOB
#define LED500_R_GPIO_PIN     GPIO_Pin_5

#define LED500_G_GPIO_PORT    GPIOB
#define LED500_G_GPIO_CLK     RCC_APB2Periph_GPIOB
#define LED500_G_GPIO_PIN     GPIO_Pin_0

#define LED500_B_GPIO_PORT    GPIOB
#define LED500_B_GPIO_CLK     RCC_APB2Periph_GPIOB
#define LED500_B_GPIO_PIN     GPIO_Pin_1

/* 七色灯颜色组合 */
#define LED500_COLOR_OFF      0x00U
#define LED500_COLOR_RED      0x01U
#define LED500_COLOR_GREEN    0x02U
#define LED500_COLOR_BLUE     0x04U
#define LED500_COLOR_YELLOW   (LED500_COLOR_RED | LED500_COLOR_GREEN)
#define LED500_COLOR_MAGENTA  (LED500_COLOR_RED | LED500_COLOR_BLUE)
#define LED500_COLOR_CYAN     (LED500_COLOR_GREEN | LED500_COLOR_BLUE)
#define LED500_COLOR_WHITE    (LED500_COLOR_RED | LED500_COLOR_GREEN | LED500_COLOR_BLUE)

#define LED500_ALL_PINS        (LED500_R_GPIO_PIN | LED500_G_GPIO_PIN | LED500_B_GPIO_PIN)
#define LED500_COLOR_CYCLE_MS  500U

/* 函数原型（供本头文件内互相调用及外部使用） */
void LED500_SetColor(uint8_t color);
void LED500_GPIO_Config(void);
void LED500_On(void);
void LED500_Off(void);
void LED500_SevenColor_Toggle(void);
void LED500_Task(void);

static const uint8_t s_led500_color_seq[] =
{
    LED500_COLOR_RED,
    LED500_COLOR_GREEN,
    LED500_COLOR_BLUE,
    LED500_COLOR_YELLOW,
    LED500_COLOR_MAGENTA,
    LED500_COLOR_CYAN,
    LED500_COLOR_WHITE
};

static uint8_t  s_led500_cycling   = 0U;
static uint8_t  s_led500_index     = 0U;
static uint32_t s_led500_last_tick = 0U;

static void LED500_SetChannel(uint16_t pin, uint8_t on)
{
    if (on != 0U)
    {
        GPIO_ResetBits(LED500_R_GPIO_PORT, pin);
    }
    else
    {
        GPIO_SetBits(LED500_R_GPIO_PORT, pin);
    }
}

void LED500_SetColor(uint8_t color)
{
    LED500_SetChannel(LED500_R_GPIO_PIN, (color & LED500_COLOR_RED) != 0U ? 1U : 0U);
    LED500_SetChannel(LED500_G_GPIO_PIN, (color & LED500_COLOR_GREEN) != 0U ? 1U : 0U);
    LED500_SetChannel(LED500_B_GPIO_PIN, (color & LED500_COLOR_BLUE) != 0U ? 1U : 0U);
}

void LED500_GPIO_Config(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_APB2PeriphClockCmd(LED500_R_GPIO_CLK, ENABLE);

    /* 先置高 ODR 再初始化，避免 GPIO_Init 完成瞬间灯闪一下 */
    GPIO_SetBits(LED500_R_GPIO_PORT, LED500_ALL_PINS);

    GPIO_InitStructure.GPIO_Pin   = LED500_ALL_PINS;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(LED500_R_GPIO_PORT, &GPIO_InitStructure);

    s_led500_cycling = 0U;
    LED500_SetColor(LED500_COLOR_OFF);
}

void LED500_On(void)
{
    s_led500_cycling = 0U;
    LED500_SetColor(LED500_COLOR_WHITE);
}

void LED500_Off(void)
{
    s_led500_cycling = 0U;
    LED500_SetColor(LED500_COLOR_OFF);
}

void LED500_SevenColor_Toggle(void)
{
    if (s_led500_cycling != 0U)
    {
        s_led500_cycling = 0U;
        LED500_SetColor(LED500_COLOR_OFF);
    }
    else
    {
        s_led500_cycling = 1U;
        s_led500_index = 0U;
        LED500_SetColor(s_led500_color_seq[s_led500_index]);
        s_led500_last_tick = GetTick();
    }
}

void LED500_Task(void)
{
    if (s_led500_cycling == 0U)
    {
        return;
    }

    if ((GetTick() - s_led500_last_tick) >= LED500_COLOR_CYCLE_MS)
    {
        s_led500_last_tick = GetTick();
        s_led500_index++;
        if (s_led500_index >= (uint8_t)(sizeof(s_led500_color_seq) / sizeof(s_led500_color_seq[0])))
        {
            s_led500_index = 0U;
        }
        LED500_SetColor(s_led500_color_seq[s_led500_index]);
    }
}

#endif
