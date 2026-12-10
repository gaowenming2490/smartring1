#include "bsp_delay.h"
#include "bsp_led.h"

#define LED_ALL_PINS        (LED_R_GPIO_PIN | LED_G_GPIO_PIN | LED_B_GPIO_PIN)
#define LED_COLOR_CYCLE_MS  300U

static const uint8_t s_color_seq[] =
{
    LED_COLOR_RED,
    LED_COLOR_GREEN,
    LED_COLOR_BLUE,
    LED_COLOR_YELLOW,
    LED_COLOR_MAGENTA,
    LED_COLOR_CYAN,
    LED_COLOR_WHITE
};

static uint8_t s_cycling = 0U;
static uint8_t s_index = 0U;
static uint32_t s_last_tick = 0U;

static void LED_SetChannel(uint16_t pin, uint8_t on)
{
    if (on != 0U)
    {
        GPIO_ResetBits(LED_R_GPIO_PORT, pin);
    }
    else
    {
        GPIO_SetBits(LED_R_GPIO_PORT, pin);
    }
}

void LED_SetColor(uint8_t color)
{
    LED_SetChannel(LED_R_GPIO_PIN, (color & LED_COLOR_RED) != 0U ? 1U : 0U);
    LED_SetChannel(LED_G_GPIO_PIN, (color & LED_COLOR_GREEN) != 0U ? 1U : 0U);
    LED_SetChannel(LED_B_GPIO_PIN, (color & LED_COLOR_BLUE) != 0U ? 1U : 0U);
}

void LED_GPIO_Config(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_APB2PeriphClockCmd(LED_R_GPIO_CLK, ENABLE);

    /* 先置高 ODR 再初始化，避免 GPIO_Init 完成瞬间灯闪一下 */
    GPIO_SetBits(LED_R_GPIO_PORT, LED_ALL_PINS);

    GPIO_InitStructure.GPIO_Pin   = LED_ALL_PINS;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(LED_R_GPIO_PORT, &GPIO_InitStructure);

    s_cycling = 0U;
    LED_SetColor(LED_COLOR_OFF);
}

void LED_On(void)
{
    s_cycling = 0U;
    LED_SetColor(LED_COLOR_WHITE);
}

void LED_Off(void)
{
    s_cycling = 0U;
    LED_SetColor(LED_COLOR_OFF);
}

void LED_SevenColor_Toggle(void)
{
    if (s_cycling != 0U)
    {
        s_cycling = 0U;
        LED_SetColor(LED_COLOR_OFF);
    }
    else
    {
        s_cycling = 1U;
        s_index = 0U;
        LED_SetColor(s_color_seq[s_index]);
        s_last_tick = GetTick();
    }
}

void LED_Task(void)
{
    if (s_cycling == 0U)
    {
        return;
    }

    if ((GetTick() - s_last_tick) >= LED_COLOR_CYCLE_MS)
    {
        s_last_tick = GetTick();
        s_index++;
        if (s_index >= (uint8_t)(sizeof(s_color_seq) / sizeof(s_color_seq[0])))
        {
            s_index = 0U;
        }
        LED_SetColor(s_color_seq[s_index]);
    }
}
