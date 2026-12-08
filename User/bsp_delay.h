#ifndef __BSP_DELAY_H
 #define __BSP_DELAY_H
 #include "stm32f10x.h"
 void Delay(__IO uint32_t nCount);
 #define DELAY_SHORT       ((uint32_t)0xC0000)
 #define DELAY_GAP         ((uint32_t)0x120000)
 #define DELAY_LONG        ((uint32_t)0x240000)
#define DELAY_ROUND_END ((uint32_t)0xB40000)
 #endif