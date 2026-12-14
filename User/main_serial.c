#include "stm32f10x.h"
#include "bsp_delay.h"
#include "bsp_led.h"
#include "bsp_key.h"
#include "bsp_beep.h"
#include "bsp_usart.h"

/*
 * main_serial.c —— 串行（串口通信）版本调度（本次新建，上午的 main.c 保留不动）
 *
 * 功能：
 *   1) 原按键功能保留：K1(PA0)/K2(PC13) 松开沿触发，控制七色灯 / SOS 蜂鸣器；
 *   2) 串口上报：每次按键有效操作后，通过 USART1(115200) 向上位机发送状态；
 *   3) 串口命令：上位机发送单字符命令即可控制，收到后回显执行结果：
 *        '1' 或 'A' —— 七色灯开始循环
 *        '2' 或 'B' —— 七色灯熄灭
 *        '3' 或 'C' —— 蜂鸣器开始 SOS
 *        '4' 或 'D' —— 蜂鸣器停止
 *        '?'           —— 发送命令帮助
 */
#define KEY_DEBOUNCE_MS  20U

/* 灯和蜂鸣器的状态影子变量：避免重复切换，保证按键与串口两条路径一致 */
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
        LED_SevenColor_Toggle();
        s_led_cycle_on = 1U;
    }
}

static void LED_Cycle_Stop(void)
{
    if (s_led_cycle_on != 0U)
    {
        LED_SevenColor_Toggle();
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
        case '1':
        case 'A':
        case 'a':
            LED_Cycle_Start();
            USART1_SendString("CMD: LED seven-color START\r\n");
            break;

        case '2':
        case 'B':
        case 'b':
            LED_Cycle_Stop();
            USART1_SendString("CMD: LED OFF\r\n");
            break;

        case '3':
        case 'C':
        case 'c':
            SOS_Start();
            USART1_SendString("CMD: BEEP SOS START\r\n");
            break;

        case '4':
        case 'D':
        case 'd':
            SOS_Stop();
            USART1_SendString("CMD: BEEP STOP\r\n");
            break;

        case '?':
            USART1_SendString("CMD: 1/A LED on  2/B LED off  3/C SOS on  4/D SOS off\r\n");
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
    LED_GPIO_Config();
    KEY_GPIO_Config();
    BEEP_GPIO_Config();
    USART1_Init();

    k1_last = KEY1_IsPressed();
    k2_last = KEY2_IsPressed();

    USART1_SendString("USART1 115200 ready. Send '?' for help.\r\n");

    while (1)
    {
        LED_Task();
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
