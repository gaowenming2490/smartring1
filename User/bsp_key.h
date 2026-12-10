#ifndef __BSP_KEY_H
#define __BSP_KEY_H

#include "stm32f10x.h"

/*
 * 按键引脚：
 * K1 -> PA0，按下为高电平
 * K2 -> PC13，按下为低电平
 * 如果实际按键接法相反，只需改下面两个宏为相反值。
 */
#define KEY1_GPIO_PORT       GPIOA
#define KEY1_GPIO_CLK        RCC_APB2Periph_GPIOA
#define KEY1_GPIO_PIN        GPIO_Pin_0
#define KEY1_PRESSED_LEVEL   1U

#define KEY2_GPIO_PORT       GPIOC
#define KEY2_GPIO_CLK        RCC_APB2Periph_GPIOC
#define KEY2_GPIO_PIN        GPIO_Pin_13
#define KEY2_PRESSED_LEVEL   0U

void KEY_GPIO_Config(void);
uint8_t KEY1_IsPressed(void);
uint8_t KEY2_IsPressed(void);

#endif
