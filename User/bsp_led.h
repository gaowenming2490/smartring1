#ifndef __BSP_LED_H
#define __BSP_LED_H

/*
 * bsp_led.h —— 纯头文件模块（实现直接写在头文件内）
 * RGB 灯：R=PB5，G=PB0，B=PB1，低电平亮
 * 对应的 bsp_led.c 保留作备份，但未加入 Keil 工程编译。
 */
#include "stm32f10x.h"
#include "bsp_delay.h"      /* GetTick() */

#define LED_R_GPIO_PORT    GPIOB
#define LED_R_GPIO_CLK     RCC_APB2Periph_GPIOB
#define LED_R_GPIO_PIN     GPIO_Pin_5

#define LED_G_GPIO_PORT    GPIOB
#define LED_G_GPIO_CLK     RCC_APB2Periph_GPIOB
#define LED_G_GPIO_PIN     GPIO_Pin_0

#define LED_B_GPIO_PORT    GPIOB
#define LED_B_GPIO_CLK     RCC_APB2Periph_GPIOB
#define LED_B_GPIO_PIN     GPIO_Pin_1

/* 七色灯颜色组合 */
#define LED_COLOR_OFF      0x00U
#define LED_COLOR_RED      0x01U
#define LED_COLOR_GREEN    0x02U
#define LED_COLOR_BLUE     0x04U
#define LED_COLOR_YELLOW   (LED_COLOR_RED | LED_COLOR_GREEN)
#define LED_COLOR_MAGENTA  (LED_COLOR_RED | LED_COLOR_BLUE)
#define LED_COLOR_CYAN     (LED_COLOR_GREEN | LED_COLOR_BLUE)
#define LED_COLOR_WHITE    (LED_COLOR_RED | LED_COLOR_GREEN | LED_COLOR_BLUE)

#define LED_ALL_PINS        (LED_R_GPIO_PIN | LED_G_GPIO_PIN | LED_B_GPIO_PIN)
#define LED_COLOR_CYCLE_MS  150U

/* 函数原型（供本头文件内互相调用） */
void LED_SetColor(uint8_t color);
void LED_On(void);
void LED_Off(void);

static const uint8_t s_led_color_seq[] =
{
    LED_COLOR_RED,
    LED_COLOR_GREEN,
    LED_COLOR_BLUE,
    LED_COLOR_YELLOW,
    LED_COLOR_MAGENTA,
    LED_COLOR_CYAN,
    LED_COLOR_WHITE
};

static uint8_t  s_led_cycling   = 0U;
static uint8_t  s_led_index     = 0U;
static uint32_t s_led_last_tick = 0U;

static void LED_SetChannel(uint16_t pin, uint8_t on)
{
    if (on != 0U)
    {
        GPIO_ResetBits(LED_R_GPIO_PORT, pin);
    }
    else
    {
        GPIO_SetBits(LED_R_GPIO_PORT, pin);
    }
}

void LED_SetColor(uint8_t color)
{
    LED_SetChannel(LED_R_GPIO_PIN, (color & LED_COLOR_RED) != 0U ? 1U : 0U);
    LED_SetChannel(LED_G_GPIO_PIN, (color & LED_COLOR_GREEN) != 0U ? 1U : 0U);
    LED_SetChannel(LED_B_GPIO_PIN, (color & LED_COLOR_BLUE) != 0U ? 1U : 0U);
}

void LED_GPIO_Config(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_APB2PeriphClockCmd(LED_R_GPIO_CLK, ENABLE);

    /* 先置高 ODR 再初始化，避免 GPIO_Init 完成瞬间灯闪一下 */
    GPIO_SetBits(LED_R_GPIO_PORT, LED_ALL_PINS);

    GPIO_InitStructure.GPIO_Pin   = LED_ALL_PINS;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(LED_R_GPIO_PORT, &GPIO_InitStructure);

    s_led_cycling = 0U;
    LED_SetColor(LED_COLOR_OFF);
}

void LED_On(void)
{
    s_led_cycling = 0U;
    LED_SetColor(LED_COLOR_WHITE);
}

void LED_Off(void)
{
    s_led_cycling = 0U;
    LED_SetColor(LED_COLOR_OFF);
}

void LED_SevenColor_Toggle(void)
{
    if (s_led_cycling != 0U)
    {
        s_led_cycling = 0U;
        LED_SetColor(LED_COLOR_OFF);
    }
    else
    {
        s_led_cycling = 1U;
        s_led_index = 0U;
        LED_SetColor(s_led_color_seq[s_led_index]);
        s_led_last_tick = GetTick();
    }
}

void LED_Task(void)
{
    if (s_led_cycling == 0U)
    {
        return;
    }

    if ((GetTick() - s_led_last_tick) >= LED_COLOR_CYCLE_MS)
    {
        s_led_last_tick = GetTick();
        s_led_index++;
        if (s_led_index >= (uint8_t)(sizeof(s_led_color_seq) / sizeof(s_led_color_seq[0])))
        {
            s_led_index = 0U;
        }
        LED_SetColor(s_led_color_seq[s_led_index]);
    }
}

#endif
