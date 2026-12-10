#include "bsp_delay.h"
#include "bsp_beep.h"

/*
 * SOS 摩尔斯电码：... --- ...
 *
 * 点(dit)  = 150ms 响
 * 划(dah)  = 450ms 响，正好是点的 3 倍，听感上明显区分
 * 同字母内符号间隔 = 150ms
 * 字母之间间隔     = 450ms（3 个点长，能清楚分出 S / O / S 三段）
 * 一轮结束间隔     = 1050ms（7 个点长）
 *
 * 数组按 "响时长, 静时长" 成对存放：
 *   偶数下标 = 响，奇数下标 = 静
 */
#define SOS_DOT_MS        150U
#define SOS_DASH_MS       450U
#define SOS_GAP_MS        150U
#define SOS_LETTER_MS     450U
#define SOS_ROUND_MS     1050U

static const uint16_t s_sos_seq[] =
{
    /* S: ... */
    SOS_DOT_MS,  SOS_GAP_MS,
    SOS_DOT_MS,  SOS_GAP_MS,
    SOS_DOT_MS,  SOS_LETTER_MS,

    /* O: --- */
    SOS_DASH_MS, SOS_GAP_MS,
    SOS_DASH_MS, SOS_GAP_MS,
    SOS_DASH_MS, SOS_LETTER_MS,

    /* S: ... */
    SOS_DOT_MS,  SOS_GAP_MS,
    SOS_DOT_MS,  SOS_GAP_MS,
    SOS_DOT_MS,  SOS_ROUND_MS
};

#define SOS_SEQ_LEN  ((uint8_t)(sizeof(s_sos_seq) / sizeof(s_sos_seq[0])))

static uint8_t  s_sos_active = 0U;
static uint8_t  s_index      = 0U;
static uint32_t s_next_tick  = 0U;

void BEEP_GPIO_Config(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_APB2PeriphClockCmd(BEEP_GPIO_CLK, ENABLE);

    /* 初始化前先把 ODR 置为「不响」电平，再初始化为推挽输出。
       这样上电/复位后 PA8 保持低电平，蜂鸣器不会自己响。 */
    BEEP_OFF();

    GPIO_InitStructure.GPIO_Pin   = BEEP_GPIO_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(BEEP_GPIO_PORT, &GPIO_InitStructure);

    s_sos_active = 0U;
    s_index      = 0U;
    BEEP_Off();
}

void BEEP_On(void)
{
    BEEP_ON();
}

void BEEP_Off(void)
{
    BEEP_OFF();
}

void BEEP_SOS_Toggle(void)
{
    if (s_sos_active != 0U)
    {
        s_sos_active = 0U;
        s_index      = 0U;
        BEEP_Off();
    }
    else
    {
        s_index      = 0U;
        s_next_tick  = GetTick();
        s_sos_active = 1U;
        BEEP_Off();
    }
}

void BEEP_SOS_Task(void)
{
    uint32_t now;
    uint16_t duration;

    if (s_sos_active == 0U)
    {
        return;
    }

    now = GetTick();

    /* 用有符号差值判断，兼容 SysTick 计数值回绕 */
    if ((int32_t)(now - s_next_tick) >= 0)
    {
        duration = s_sos_seq[s_index];

        if ((s_index & 1U) == 0U)
        {
            BEEP_On();          /* 响：点或划 */
        }
        else
        {
            BEEP_Off();         /* 静：符号间隔 / 字母间隔 / 一轮间隔 */
        }

        s_next_tick = now + duration;

        s_index++;
        if (s_index >= SOS_SEQ_LEN)
        {
            s_index = 0U;       /* 一轮 ... --- ... 播完，重新循环 */
        }
    }
}
