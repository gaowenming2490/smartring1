#ifndef __BSP_KEY_H
#define __BSP_KEY_H

/*
 * bsp_key.h —— 纯头文件模块（实现直接写在头文件内）
 * 按键引脚：
 * K1 -> PA0，按下为高电平
 * K2 -> PC13，按下为低电平
 * 如果实际按键接法相反，只需改下面两个宏为相反值。
 */
#include "stm32f10x.h"

#define KEY1_GPIO_PORT       GPIOA
#define KEY1_GPIO_CLK        RCC_APB2Periph_GPIOA
#define KEY1_GPIO_PIN        GPIO_Pin_0
#define KEY1_PRESSED_LEVEL   1U

#define KEY2_GPIO_PORT       GPIOC
#define KEY2_GPIO_CLK        RCC_APB2Periph_GPIOC
#define KEY2_GPIO_PIN        GPIO_Pin_13
#define KEY2_PRESSED_LEVEL   0U

void KEY_GPIO_Config(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_APB2PeriphClockCmd(KEY1_GPIO_CLK | KEY2_GPIO_CLK, ENABLE);

    /* K1：PA0，内部下拉，按下接高电平 */
    GPIO_InitStructure.GPIO_Pin   = KEY1_GPIO_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_IPD;
    GPIO_Init(KEY1_GPIO_PORT, &GPIO_InitStructure);

    /* K2：PC13，内部上拉，按下接低电平 */
    GPIO_InitStructure.GPIO_Pin   = KEY2_GPIO_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_IPU;
    GPIO_Init(KEY2_GPIO_PORT, &GPIO_InitStructure);
}

uint8_t KEY1_IsPressed(void)
{
    uint8_t level = GPIO_ReadInputDataBit(KEY1_GPIO_PORT, KEY1_GPIO_PIN);
    return (level == KEY1_PRESSED_LEVEL) ? 1U : 0U;
}

uint8_t KEY2_IsPressed(void)
{
    uint8_t level = GPIO_ReadInputDataBit(KEY2_GPIO_PORT, KEY2_GPIO_PIN);
    return (level == KEY2_PRESSED_LEVEL) ? 1U : 0U;
}

#endif
