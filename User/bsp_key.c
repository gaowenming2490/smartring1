#include "bsp_key.h"

void KEY_GPIO_Config(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_APB2PeriphClockCmd(KEY1_GPIO_CLK | KEY2_GPIO_CLK, ENABLE);

    /* K1：PA0，内部下拉，按下接高电平 */
    GPIO_InitStructure.GPIO_Pin   = KEY1_GPIO_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_IPD;
    GPIO_Init(KEY1_GPIO_PORT, &GPIO_InitStructure);

    /* K2：PC13，内部上拉，按下接低电平 */
    GPIO_InitStructure.GPIO_Pin   = KEY2_GPIO_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_IPU;
    GPIO_Init(KEY2_GPIO_PORT, &GPIO_InitStructure);
}

uint8_t KEY1_IsPressed(void)
{
    uint8_t level = GPIO_ReadInputDataBit(KEY1_GPIO_PORT, KEY1_GPIO_PIN);
    return (level == KEY1_PRESSED_LEVEL) ? 1U : 0U;
}

uint8_t KEY2_IsPressed(void)
{
    uint8_t level = GPIO_ReadInputDataBit(KEY2_GPIO_PORT, KEY2_GPIO_PIN);
    return (level == KEY2_PRESSED_LEVEL) ? 1U : 0U;
}
