#ifndef __BSP_USART_H
#define __BSP_USART_H

/*
 * bsp_usart.h —— 纯头文件模块（实现直接写在头文件内）
 * 串口：USART1，TX=PA9，RX=PA10，115200bps，8 数据位 / 1 停止位 / 无校验
 * 接收采用中断方式：收到一字符存入缓冲并置标志，主循环查询处理。
 * 收发数据统一使用 char 型。
 *
 * 本文件为本次新建，不覆盖任何已有文件。
 */
#include "stm32f10x.h"

#define USART1_BAUDRATE      115200U

/* 函数原型（供本头文件内互相调用及外部使用） */
void USART1_Init(void);
void USART1_SendByte(char ch);
void USART1_SendString(const char *str);
uint8_t USART1_GetChar(char *pch);

static volatile uint8_t s_usart_rx_flag = 0U;
static volatile char    s_usart_rx_data = 0;

/* 串口1中断服务函数必须是全局符号，供启动文件向量表调用 */
void USART1_IRQHandler(void)
{
    if (USART_GetITStatus(USART1, USART_IT_RXNE) != RESET)
    {
        s_usart_rx_data = (char)USART_ReceiveData(USART1);
        s_usart_rx_flag = 1U;
        /* 读 DR 已自动清除 RXNE 标志，无需再手动清除 */
    }
}

void USART1_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    USART_InitTypeDef USART_InitStructure;
    NVIC_InitTypeDef NVIC_InitStructure;

    /* 打开 GPIOA、USART1、AFIO 时钟 */
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA | RCC_APB2Periph_USART1 |
                           RCC_APB2Periph_AFIO, ENABLE);

    /* PA9 = USART1_TX，推挽复用输出 */
    GPIO_InitStructure.GPIO_Pin   = GPIO_Pin_9;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_AF_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    /* PA10 = USART1_RX，浮空输入 */
    GPIO_InitStructure.GPIO_Pin   = GPIO_Pin_10;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_IN_FLOATING;
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    /* 串口参数：115200 8N1，允许收发 */
    USART_InitStructure.USART_BaudRate            = USART1_BAUDRATE;
    USART_InitStructure.USART_WordLength          = USART_WordLength_8b;
    USART_InitStructure.USART_StopBits            = USART_StopBits_1;
    USART_InitStructure.USART_Parity              = USART_Parity_No;
    USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    USART_InitStructure.USART_Mode                = USART_Mode_Rx | USART_Mode_Tx;
    USART_Init(USART1, &USART_InitStructure);

    /* 使能接收中断 */
    USART_ITConfig(USART1, USART_IT_RXNE, ENABLE);

    NVIC_InitStructure.NVIC_IRQChannel                   = USART1_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority        = 1;
    NVIC_InitStructure.NVIC_IRQChannelCmd                = ENABLE;
    NVIC_Init(&NVIC_InitStructure);

    USART_Cmd(USART1, ENABLE);
}

void USART1_SendByte(char ch)
{
    while (USART_GetFlagStatus(USART1, USART_FLAG_TXE) == RESET)
    {
    }
    USART_SendData(USART1, ch);
}

void USART1_SendString(const char *str)
{
    while (*str != '\0')
    {
        USART1_SendByte(*str);
        str++;
    }
}

uint8_t USART1_GetChar(char *pch)
{
    if (s_usart_rx_flag == 0U)
    {
        return 0U;
    }

    *pch = s_usart_rx_data;
    s_usart_rx_flag = 0U;
    return 1U;
}

#endif
