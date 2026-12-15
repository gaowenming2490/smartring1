#include "stm32f10x.h"
#include "bsp_delay.h"
#include "bsp_led500.h"
#include "bsp_key.h"
#include "bsp_beep.h"
#include "bsp_usart.h"

/*
 * main_04.c —— 本次新建的调度文件（不覆盖已有 main.c / main_serial.c）
 *
 * 功能：
 *   1) 七色灯用 SysTick 精准计时，每色 500ms（bsp_led500.h）；
 *   2) 串口命令（USART1 115200）控制：
 *        '0' —— 点亮（白灯常亮）
 *        '1' —— 熄灭灯
 *        '2' —— 七色灯循环（每色 500ms）
 *        '3' —— 蜂鸣器响（SOS）
 *        '4' —— 蜂鸣器不响
 *        '?' —— 帮助
 *   3) 原按键功能保留：K1/K2 松开沿触发并串口上报。
 */
#define KEY_DEBOUNCE_MS  20U

/* 状态影子变量：保证按键与串口两条路径状态一致 */
static uint8_t s_led_cycle_on = 0U;
static uint8_t s_sos_on       = 0U;

/* 函数原型 */
static void LED_Cycle_Start(void);
static void LED_Cycle_Stop(void);
static void SOS_Start(void);
static void SOS_Stop(void);
static void USART1_ProcessCommand(char ch);

static void LED_Cycle_Start(void)
{
    if (s_led_cycle_on == 0U)
    {
        LED500_SevenColor_Toggle();
        s_led_cycle_on = 1U;
    }
}

static void LED_Cycle_Stop(void)
{
    if (s_led_cycle_on != 0U)
    {
        LED500_SevenColor_Toggle();
        s_led_cycle_on = 0U;
    }
}

static void SOS_Start(void)
{
    if (s_sos_on == 0U)
    {
        BEEP_SOS_Toggle();
        s_sos_on = 1U;
    }
}

static void SOS_Stop(void)
{
    if (s_sos_on != 0U)
    {
        BEEP_SOS_Toggle();
        s_sos_on = 0U;
    }
}

static void USART1_ProcessCommand(char ch)
{
    switch (ch)
    {
        case '0':
            LED_Cycle_Stop();
            LED500_On();                /* 白灯常亮 */
            USART1_SendString("CMD: LED ON (white)\r\n");
            break;

        case '1':
            LED_Cycle_Stop();
            LED500_Off();               /* 熄灭 */
            USART1_SendString("CMD: LED OFF\r\n");
            break;

        case '2':
            LED_Cycle_Start();          /* 七色循环，每色 500ms */
            USART1_SendString("CMD: LED seven-color START (500ms/color)\r\n");
            break;

        case '3':
            SOS_Start();                /* 蜂鸣器响（SOS） */
            USART1_SendString("CMD: BEEP SOS ON\r\n");
            break;

        case '4':
            SOS_Stop();                 /* 蜂鸣器停 */
            USART1_SendString("CMD: BEEP OFF\r\n");
            break;

        case '?':
            USART1_SendString("CMD: 0 LED on  1 LED off  2 seven-color  3 BEEP on  4 BEEP off\r\n");
            break;

        default:
            USART1_SendString("ERR: unknown command, send '?' for help\r\n");
            break;
    }
}

int main(void)
{
    uint8_t k1_now;
    uint8_t k1_last;
    uint8_t k2_now;
    uint8_t k2_last;
    char    ch;

    Delay_Init();
    LED500_GPIO_Config();
    KEY_GPIO_Config();
    BEEP_GPIO_Config();
    USART1_Init();

    k1_last = KEY1_IsPressed();
    k2_last = KEY2_IsPressed();

    USART1_SendString("USART1 115200 ready. Send '?' for help.\r\n");

    while (1)
    {
        LED500_Task();
        BEEP_SOS_Task();

        /* 串口接收：收到字符就解析命令 */
        if (USART1_GetChar(&ch) != 0U)
        {
            USART1_ProcessCommand(ch);
        }

        /* K1：松开沿触发，切换七色灯并上报 */
        k1_now = KEY1_IsPressed();
        if (k1_now != k1_last)
        {
            Delay_ms(KEY_DEBOUNCE_MS);
            k1_now = KEY1_IsPressed();

            if ((k1_now == 0U) && (k1_last != 0U))
            {
                if (s_led_cycle_on != 0U)
                {
                    LED_Cycle_Stop();
                    USART1_SendString("KEY K1 release: LED OFF\r\n");
                }
                else
                {
                    LED_Cycle_Start();
                    USART1_SendString("KEY K1 release: LED seven-color START\r\n");
                }
            }
            k1_last = k1_now;
        }

        /* K2：松开沿触发，切换 SOS 并上报 */
        k2_now = KEY2_IsPressed();
        if (k2_now != k2_last)
        {
            Delay_ms(KEY_DEBOUNCE_MS);
            k2_now = KEY2_IsPressed();

            if ((k2_now == 0U) && (k2_last != 0U))
            {
                if (s_sos_on != 0U)
                {
                    SOS_Stop();
                    USART1_SendString("KEY K2 release: BEEP STOP\r\n");
                }
                else
                {
                    SOS_Start();
                    USART1_SendString("KEY K2 release: BEEP SOS START\r\n");
                }
            }
            k2_last = k2_now;
        }
    }
}
