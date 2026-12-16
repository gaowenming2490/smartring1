#include "stm32f10x.h"
#include "bsp_delay.h"
#include "bsp_usart.h"
#include "bsp_wendu.h"
#include "bsp_key.h"
#include "bsp_beep.h"
#include "bsp_led500.h"

/*
 * main_wendu.c —— DHT11 温湿度采集 + 按键控制（不覆盖已有 main.c / main_04.c / main_serial.c）
 *
 * 功能：
 *   1) 每 2s 读取一次 DHT11（满足说明书 >=2s 通信间隔），串口打印温湿度；
 *   2) K1(PA0) 松开：七色灯开/关切换（每色 500ms，来自 bsp_led500.h）；
 *   3) K2(PC13) 松开：蜂鸣器 SOS 响/停切换（来自 bsp_beep.h）；
 *   4) 串口命令（char，USART1 115200）：
 *        '1' —— 立即读一次温湿度并打印
 *        '0' —— 暂停温湿度自动打印
 *        '2' —— 恢复温湿度自动打印
 *        '?' —— 帮助
 */
#define WENDU_READ_INTERVAL_MS  2000U
#define KEY_DEBOUNCE_MS         20U

/* 状态影子变量：保证按键切换的一致性 */
static uint8_t s_led_cycle_on = 0U;
static uint8_t s_sos_on       = 0U;

/* 函数原型 */
static void LED_Cycle_Start(void);
static void LED_Cycle_Stop(void);
static void SOS_Start(void);
static void SOS_Stop(void);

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

/* 把 0~99 的整数按两位十进制发送，避免用 printf 依赖微库 */
static void WENDU_Send2Digit(uint8_t val)
{
    USART1_SendByte((char)('0' + (val / 10U)));
    USART1_SendByte((char)('0' + (val % 10U)));
}

static void WENDU_Print(uint8_t data[5])
{
    uint8_t h_int  = data[0];
    uint8_t h_dec  = data[1];
    uint8_t t_int  = data[2];
    uint8_t t_low  = data[3];
    uint8_t neg    = 0U;

    if ((t_low & 0x80U) != 0U)
    {
        neg = 1U;
        t_low &= 0x7FU;
    }

    USART1_SendString("Humi: ");
    WENDU_Send2Digit(h_int);
    USART1_SendByte('.');
    WENDU_Send2Digit(h_dec);
    USART1_SendString(" %RH  Temp: ");
    if (neg != 0U)
    {
        USART1_SendByte('-');
    }
    WENDU_Send2Digit(t_int);
    USART1_SendByte('.');
    WENDU_Send2Digit(t_low);
    USART1_SendString(" C\r\n");
}

static void WENDU_ReadAndPrint(void)
{
    uint8_t data[5] = {0U, 0U, 0U, 0U, 0U};
    uint8_t ret = WENDU_Read(data);

    if (ret == WENDU_OK)
    {
        WENDU_Print(data);
    }
    else if (ret == WENDU_ERR_CHECKSUM)
    {
        /* 校验失败时打印原始 5 字节，便于判断是采样时序还是接线问题 */
        USART1_SendString("ERR: checksum fail, raw(hex): ");
        {
            uint8_t i;
            const char hex[] = "0123456789ABCDEF";
            for (i = 0U; i < 5U; i++)
            {
                USART1_SendByte(hex[(data[i] >> 4) & 0x0FU]);
                USART1_SendByte(hex[data[i] & 0x0FU]);
                USART1_SendByte(' ');
            }
        }
        USART1_SendString("\r\n");
    }
    else
    {
        /* 打印失败阶段：1=等响应低 2=等响应高 3=等数据起始低 4=等数据位高 */
        USART1_SendString("ERR: DHT11 no response, stage=");
        USART1_SendByte((char)('0' + WENDU_GetFailStage()));
        USART1_SendString("\r\n");
    }
}

static void USART1_ProcessCommand(char ch, uint8_t *p_auto_print, uint32_t *p_last_read)
{
    switch (ch)
    {
        case '1':
            WENDU_ReadAndPrint();
            break;
        case '0':
            *p_auto_print = 0U;
            USART1_SendString("CMD: auto print OFF\r\n");
            break;
        case '2':
            *p_auto_print = 1U;
            *p_last_read = GetTick();
            USART1_SendString("CMD: auto print ON\r\n");
            break;
        case '?':
            USART1_SendString("CMD: 1 read now  0 pause  2 resume; K1 LED  K2 BEEP SOS\r\n");
            break;
        default:
            break;
    }
}

int main(void)
{
    uint32_t last_read = 0U;
    uint8_t  auto_print = 1U;
    uint8_t  k1_now, k1_last;
    uint8_t  k2_now, k2_last;
    char     ch;

    Delay_Init();
    LED500_GPIO_Config();
    KEY_GPIO_Config();
    BEEP_GPIO_Config();
    WENDU_Init();
    USART1_Init();

    k1_last = KEY1_IsPressed();
    k2_last = KEY2_IsPressed();

    /* 上电后等待传感器稳定（说明书：上电后等 2s 再读） */
    Delay_ms(2000U);

    USART1_SendString("DHT11+KEY ready. CMD: 1 read  0 pause  2 resume  ? help\r\n");

    while (1)
    {
        uint32_t now = GetTick();

        /* 七色灯 / SOS 节拍任务 */
        LED500_Task();
        BEEP_SOS_Task();

        /* 温湿度定时读取 */
        if ((auto_print != 0U) && ((now - last_read) >= WENDU_READ_INTERVAL_MS))
        {
            last_read = now;
            WENDU_ReadAndPrint();
        }

        /* 串口命令 */
        if (USART1_GetChar(&ch) != 0U)
        {
            USART1_ProcessCommand(ch, &auto_print, &last_read);
        }

        /* K1：松开沿触发，切换七色灯 */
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

        /* K2：松开沿触发，切换 SOS 蜂鸣器 */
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
