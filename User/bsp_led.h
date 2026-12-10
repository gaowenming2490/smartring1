#ifndef __BSP_LED_H
#define __BSP_LED_H

#include "stm32f10x.h"

/* RGB 灯：R=PB5，G=PB0，B=PB1，低电平亮 */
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

void LED_GPIO_Config(void);
void LED_SetColor(uint8_t color);
void LED_On(void);
void LED_Off(void);
void LED_SevenColor_Toggle(void);
void LED_Task(void);

#endif
