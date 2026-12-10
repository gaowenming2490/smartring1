#ifndef __BSP_BEEP_H
#define __BSP_BEEP_H

#include "stm32f10x.h"

/*
 * 蜂鸣器：PA8
 * 实测本板为「高电平响、低电平停」（上电拉高会响，复位浮空不响）。
 * 若换板后现象相反，把下面两行宏对调即可。
 */
#define BEEP_GPIO_PORT    GPIOA
#define BEEP_GPIO_CLK     RCC_APB2Periph_GPIOA
#define BEEP_GPIO_PIN     GPIO_Pin_8

#define BEEP_ON()         GPIO_SetBits(BEEP_GPIO_PORT, BEEP_GPIO_PIN)
#define BEEP_OFF()        GPIO_ResetBits(BEEP_GPIO_PORT, BEEP_GPIO_PIN)

void BEEP_GPIO_Config(void);
void BEEP_On(void);
void BEEP_Off(void);
void BEEP_SOS_Toggle(void);
void BEEP_SOS_Task(void);

#endif
