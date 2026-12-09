#include "stm32f10x.h"


#define RGB_R_PORT   GPIOB
#define RGB_R_PIN    GPIO_Pin_5
#define RGB_G_PORT   GPIOB
#define RGB_G_PIN    GPIO_Pin_0
#define RGB_B_PORT   GPIOB
#define RGB_B_PIN    GPIO_Pin_1

#define RGB_R_ON()   GPIO_ResetBits(RGB_R_PORT, RGB_R_PIN)
#define RGB_R_OFF()  GPIO_SetBits(RGB_R_PORT, RGB_R_PIN)
#define RGB_G_ON()   GPIO_ResetBits(RGB_G_PORT, RGB_G_PIN)
#define RGB_G_OFF()  GPIO_SetBits(RGB_G_PORT, RGB_G_PIN)
#define RGB_B_ON()   GPIO_ResetBits(RGB_B_PORT, RGB_B_PIN)
#define RGB_B_OFF()  GPIO_SetBits(RGB_B_PORT, RGB_B_PIN)

#define RGB_COLOR_OFF     0x00
#define RGB_COLOR_RED     0x01
#define RGB_COLOR_GREEN   0x02
#define RGB_COLOR_BLUE    0x04
#define RGB_COLOR_YELLOW  0x03 
#define RGB_COLOR_MAGENTA 0x05  
#define RGB_COLOR_CYAN    0x06  
#define RGB_COLOR_WHITE   0x07  

static void Delay_ms(uint32_t ms)
{
    uint32_t i;

    SysTick->LOAD = (uint32_t)(SystemCoreClock / 1000UL) - 1UL;  /* 1ms */
    SysTick->VAL  = 0UL;
    SysTick->CTRL = SysTick_CTRL_ENABLE_Msk | SysTick_CTRL_CLKSOURCE_Msk;

    for (i = 0; i < ms; i++)
    {
        while ((SysTick->CTRL & SysTick_CTRL_COUNTFLAG_Msk) == 0UL)
        {
        }
    }

    SysTick->CTRL = 0UL;
}

static void RGB_SetColor(uint8_t color)
{
    (color & 0x01) ? RGB_R_ON()  : RGB_R_OFF();
    (color & 0x02) ? RGB_G_ON()  : RGB_G_OFF();
    (color & 0x04) ? RGB_B_ON()  : RGB_B_OFF();
}

static void RGB_GPIO_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);

    GPIO_InitStructure.GPIO_Pin   = RGB_R_PIN | RGB_G_PIN | RGB_B_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOB, &GPIO_InitStructure);

    RGB_SetColor(RGB_COLOR_OFF);
}

int main(void)
{
    uint8_t i;
    const uint8_t color_seq[] =
    {
        RGB_COLOR_RED,
        RGB_COLOR_GREEN,
        RGB_COLOR_BLUE,
        RGB_COLOR_YELLOW,
        RGB_COLOR_MAGENTA,
        RGB_COLOR_CYAN,
        RGB_COLOR_WHITE
    };

    RGB_GPIO_Init();

    while (1)
    {
        for (i = 0; i < sizeof(color_seq) / sizeof(color_seq[0]); i++)
        {
            RGB_SetColor(color_seq[i]);
            Delay_ms(100);                  /* ? 1s */

           
        }
    }
}
