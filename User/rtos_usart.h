#ifndef __RTOS_USART_H
#define __RTOS_USART_H

/* ------------------------------------------------------------------
 * rtos_usart.h —— FreeRTOS 版 USART1 驱动（纯头文件）
 * 与 bsp_usart.h 二选一，不要同时包含（两者都定义 USART1_IRQHandler）。
 * 串口：PA9(TX) / PA10(RX)，115200-8-N-1
 * 接收中断把字符送入队列 g_uartQueue，由 UART 任务取走解析。
 * ------------------------------------------------------------------ */

#include "stm32f10x.h"
#include "FreeRTOS.h"
#include "queue.h"
#include "task.h"
#include <stdio.h>
#include <stdarg.h>

/* 在 rtos_app.c 中定义 */
extern QueueHandle_t g_uartQueue;

void RTOS_USART1_Init(void);
void RTOS_USART1_SendByte(char ch);
void RTOS_USART1_SendString(const char *str);
void RTOS_USART1_Printf(const char *fmt, ...);

/* 串口中断：收到字符 -> 队列（中断优先级必须设为 5） */
void USART1_IRQHandler(void)
{
    BaseType_t xHigherPriorityTaskWoken;
    char ch;

    if (USART_GetITStatus(USART1, USART_IT_RXNE) != RESET) {
        ch = (char)USART_ReceiveData(USART1);
        xHigherPriorityTaskWoken = pdFALSE;
        if (g_uartQueue != NULL) {
            xQueueSendFromISR(g_uartQueue, &ch, &xHigherPriorityTaskWoken);
        }
        portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
    }
}

void RTOS_USART1_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    USART_InitTypeDef USART_InitStructure;
    NVIC_InitTypeDef NVIC_InitStructure;

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA | RCC_APB2Periph_USART1 |
                           RCC_APB2Periph_AFIO, ENABLE);

    /* PA9 = TX，推挽复用 */
    GPIO_InitStructure.GPIO_Pin   = GPIO_Pin_9;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_AF_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    /* PA10 = RX，浮空输入 */
    GPIO_InitStructure.GPIO_Pin  = GPIO_Pin_10;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    USART_InitStructure.USART_BaudRate            = 115200;
    USART_InitStructure.USART_WordLength          = USART_WordLength_8b;
    USART_InitStructure.USART_StopBits            = USART_StopBits_1;
    USART_InitStructure.USART_Parity              = USART_Parity_No;
    USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    USART_InitStructure.USART_Mode                = USART_Mode_Rx | USART_Mode_Tx;
    USART_Init(USART1, &USART_InitStructure);

    USART_ITConfig(USART1, USART_IT_RXNE, ENABLE);

    /* FreeRTOS 要求：调用 API 的中断优先级数值 >= 5 */
    NVIC_InitStructure.NVIC_IRQChannel                   = USART1_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 5;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority        = 0;
    NVIC_InitStructure.NVIC_IRQChannelCmd                = ENABLE;
    NVIC_Init(&NVIC_InitStructure);

    USART_Cmd(USART1, ENABLE);
}

void RTOS_USART1_SendByte(char ch)
{
    while (USART_GetFlagStatus(USART1, USART_FLAG_TXE) == RESET) {
    }
    USART_SendData(USART1, (uint16_t)ch);
}

void RTOS_USART1_SendString(const char *str)
{
    while (*str != '\0') {
        RTOS_USART1_SendByte(*str);
        str++;
    }
}

void RTOS_USART1_Printf(const char *fmt, ...)
{
    char buf[128];
    va_list ap;
    int len;

    va_start(ap, fmt);
    len = vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);

    if (len <= 0) {
        return;
    }
    if (len > (int)sizeof(buf)) {
        len = (int)sizeof(buf);
    }
    RTOS_USART1_SendString(buf);
}

#endif /* __RTOS_USART_H */
