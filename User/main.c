#include "stm32f10x.h"
#include "bsp_delay.h"
#include "bsp_led.h"
#include "bsp_key.h"
#include "bsp_beep.h"

/*
 * main.c 只负责启动各 BSP 模块并调度功能：
 *   K1(PA0)  松开后：七色灯开始循环；再松开一次：熄灭
 *   K2(PC13) 松开后：蜂鸣器循环发出 SOS(... --- ...)；再松开一次：停止
 *
 * 按键采用「延时消抖 + 松开沿触发」：
 *   只有在按下之后松开才当成一次有效操作，按住不放不会重复触发。
 */
#define KEY_DEBOUNCE_MS  20U

int main(void)
{
    uint8_t k1_now;
    uint8_t k1_last;
    uint8_t k2_now;
    uint8_t k2_last;

    Delay_Init();
    LED_GPIO_Config();
    KEY_GPIO_Config();
    BEEP_GPIO_Config();

    k1_last = KEY1_IsPressed();
    k2_last = KEY2_IsPressed();

    while (1)
    {
        LED_Task();
        BEEP_SOS_Task();

        k1_now = KEY1_IsPressed();
        if (k1_now != k1_last)
        {
            Delay_ms(KEY_DEBOUNCE_MS);          /* 等抖动过去 */
            k1_now = KEY1_IsPressed();

            /* 松开沿：上次按下(非0)，现在松开(0) */
            if ((k1_now == 0U) && (k1_last != 0U))
            {
                LED_SevenColor_Toggle();
            }
            k1_last = k1_now;
        }

        k2_now = KEY2_IsPressed();
        if (k2_now != k2_last)
        {
            Delay_ms(KEY_DEBOUNCE_MS);
            k2_now = KEY2_IsPressed();

            /* 松开沿：上次按下(非0)，现在松开(0) */
            if ((k2_now == 0U) && (k2_last != 0U))
            {
                BEEP_SOS_Toggle();
            }
            k2_last = k2_now;
        }
    }
}
