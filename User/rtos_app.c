/* ------------------------------------------------------------------
 * rtos_app.c —— STM32F103C8 + 标准外设库(SPL) + FreeRTOS v11.3.3
 * 用 5 个独立任务实现：
 *   1) RGB 七色灯循环      LED_Task
 *   2) 双按键控制          KEY_Task
 *   3) 串口命令控制        UART_Task
 *   4) 蜂鸣器 SOS 响应     BEEP_Task
 *   5) DHT11 温湿度采集    DHT_Task
 *
 * 硬件（沿用工程现有接线）：
 *   RGB: PB5=R, PB0=G, PB1=B，低电平亮
 *   K1: PA0（按下高电平，内部下拉）  K2: PC13（按下低电平，内部上拉）
 *   蜂鸣器: PA8，高电平响
 *   DHT11: PE6（bsp_wendu.h）
 *   串口: USART1 PA9/PA10, 115200
 *
 * 注意：本 Keil 工程 C99 选项关闭，代码按 C90 编写（变量声明置于块首）。
 * ------------------------------------------------------------------ */

#include "stm32f10x.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "semphr.h"

#include "bsp_delay.h"
#include "bsp_key.h"
#include "bsp_wendu.h"
#include "rtos_usart.h"

/* ==================== 硬件底层宏 ==================== */
#define RGB_GPIO_PORT     GPIOB
#define RGB_GPIO_CLK      RCC_APB2Periph_GPIOB
#define RGB_PIN_R         GPIO_Pin_5
#define RGB_PIN_G         GPIO_Pin_0
#define RGB_PIN_B         GPIO_Pin_1
#define RGB_ALL_PINS      (RGB_PIN_R | RGB_PIN_G | RGB_PIN_B)

#define RGB_ON(pin)       GPIO_ResetBits(RGB_GPIO_PORT, (pin))
#define RGB_OFF(pin)      GPIO_SetBits(RGB_GPIO_PORT, (pin))

#define C_OFF             0x00U
#define C_RED             0x01U
#define C_GREEN           0x02U
#define C_BLUE            0x04U
#define C_YELLOW          (C_RED | C_GREEN)
#define C_MAGENTA         (C_RED | C_BLUE)
#define C_CYAN            (C_GREEN | C_BLUE)
#define C_WHITE           (C_RED | C_GREEN | C_BLUE)

#define BEEP_GPIO_PORT    GPIOA
#define BEEP_GPIO_CLK     RCC_APB2Periph_GPIOA
#define BEEP_GPIO_PIN     GPIO_Pin_8
#define BEEP_ON()         GPIO_SetBits(BEEP_GPIO_PORT, BEEP_GPIO_PIN)
#define BEEP_OFF()        GPIO_ResetBits(BEEP_GPIO_PORT, BEEP_GPIO_PIN)

#define KEY_DEBOUNCE_MS   20U
#define DHT_INTERVAL_MS   2000U
#define SOS_SEQ_LEN       ((uint8_t)(sizeof(s_sos_seq) / sizeof(s_sos_seq[0])))

/* ==================== 共享状态 ==================== */
typedef struct {
    uint8_t  ledCycleOn;     /* RGB 七色循环开关 */
    uint8_t  beepSosOn;      /* SOS 蜂鸣开关 */
    uint8_t  autoPrint;      /* 温湿度自动采集打印开关 */
    uint32_t ledPeriodMs;    /* 每色停留时间 */
    uint8_t  temperature;    /* 温度整数 */
    uint8_t  humidity;       /* 湿度整数 */
    uint8_t  dhtValid;       /* 最近一次采集成功标志 */
} AppState_t;

static AppState_t        g_state;
static SemaphoreHandle_t g_stateMutex;
static TaskHandle_t      g_dhtTask;
QueueHandle_t            g_uartQueue;    /* rtos_usart.h 中 extern */

/* 七色顺序 */
static const uint8_t s_color_seq[7] = {
    C_RED, C_GREEN, C_BLUE, C_YELLOW, C_MAGENTA, C_CYAN, C_WHITE
};

/* SOS: ... --- ...（响时长, 静时长 成对） */
static const uint16_t s_sos_seq[] = {
    150U, 150U,  150U, 150U,  150U, 450U,   /* S: ... */
    450U, 150U,  450U, 150U,  450U, 450U,   /* O: --- */
    150U, 150U,  150U, 150U,  150U, 1050U   /* S: ... */
};

/* ==================== GPIO 初始化 ==================== */
static void RGB_SetColor(uint8_t color);

static void RGB_GPIO_Config(void)
{
    GPIO_InitTypeDef gpio;

    RCC_APB2PeriphClockCmd(RGB_GPIO_CLK, ENABLE);
    GPIO_SetBits(RGB_GPIO_PORT, RGB_ALL_PINS);   /* 先灭灯，避免初始化瞬间闪烁 */
    gpio.GPIO_Pin   = RGB_ALL_PINS;
    gpio.GPIO_Mode  = GPIO_Mode_Out_PP;
    gpio.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(RGB_GPIO_PORT, &gpio);
    RGB_SetColor(C_OFF);
}

static void RGB_SetColor(uint8_t color)
{
    if ((color & C_RED) != 0U) { RGB_ON(RGB_PIN_R); } else { RGB_OFF(RGB_PIN_R); }
    if ((color & C_GREEN) != 0U) { RGB_ON(RGB_PIN_G); } else { RGB_OFF(RGB_PIN_G); }
    if ((color & C_BLUE) != 0U) { RGB_ON(RGB_PIN_B); } else { RGB_OFF(RGB_PIN_B); }
}

static void BEEP_GPIO_Config(void)
{
    GPIO_InitTypeDef gpio;

    RCC_APB2PeriphClockCmd(BEEP_GPIO_CLK, ENABLE);
    BEEP_OFF();
    gpio.GPIO_Pin   = BEEP_GPIO_PIN;
    gpio.GPIO_Mode  = GPIO_Mode_Out_PP;
    gpio.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(BEEP_GPIO_PORT, &gpio);
    BEEP_OFF();
}

/* ================================================================
 * 任务 1：RGB 七色循环
 * ================================================================ */
static void LED_Task(void *argument)
{
    uint8_t  i;
    uint8_t  on;
    uint32_t period;

    (void)argument;

    for (;;) {
        xSemaphoreTake(g_stateMutex, portMAX_DELAY);
        on     = g_state.ledCycleOn;
        period = g_state.ledPeriodMs;
        xSemaphoreGive(g_stateMutex);

        if (on == 0U) {
            RGB_SetColor(C_OFF);
            vTaskDelay(pdMS_TO_TICKS(50));
            continue;
        }

        for (i = 0U; i < 7U; i++) {
            RGB_SetColor(s_color_seq[i]);
            vTaskDelay(pdMS_TO_TICKS(period));

            /* 每拍刷新参数，支持串口实时调速 / 停止 */
            xSemaphoreTake(g_stateMutex, portMAX_DELAY);
            on     = g_state.ledCycleOn;
            period = g_state.ledPeriodMs;
            xSemaphoreGive(g_stateMutex);
            if (on == 0U) {
                break;
            }
        }
    }
}

/* ================================================================
 * 任务 2：按键扫描（松开沿触发）
 *   K1 -> RGB 七色循环开/关
 *   K2 -> 蜂鸣器 SOS 开/关
 * ================================================================ */
static void KEY_Task(void *argument)
{
    uint8_t k1_last;
    uint8_t k2_last;
    uint8_t k1_now;
    uint8_t k2_now;
    uint8_t on;

    (void)argument;
    k1_last = KEY1_IsPressed();
    k2_last = KEY2_IsPressed();

    for (;;) {
        k1_now = KEY1_IsPressed();
        if (k1_now != k1_last) {
            vTaskDelay(pdMS_TO_TICKS(KEY_DEBOUNCE_MS));
            k1_now = KEY1_IsPressed();
            if ((k1_now == 0U) && (k1_last != 0U)) {
                xSemaphoreTake(g_stateMutex, portMAX_DELAY);
                g_state.ledCycleOn = (uint8_t)!g_state.ledCycleOn;
                on = g_state.ledCycleOn;
                xSemaphoreGive(g_stateMutex);
                RTOS_USART1_Printf("[KEY1] RGB cycle %s\r\n", on ? "ON" : "OFF");
            }
            k1_last = k1_now;
        }

        k2_now = KEY2_IsPressed();
        if (k2_now != k2_last) {
            vTaskDelay(pdMS_TO_TICKS(KEY_DEBOUNCE_MS));
            k2_now = KEY2_IsPressed();
            if ((k2_now == 0U) && (k2_last != 0U)) {
                xSemaphoreTake(g_stateMutex, portMAX_DELAY);
                g_state.beepSosOn = (uint8_t)!g_state.beepSosOn;
                on = g_state.beepSosOn;
                xSemaphoreGive(g_stateMutex);
                RTOS_USART1_Printf("[KEY2] BEEP SOS %s\r\n", on ? "ON" : "OFF");
            }
            k2_last = k2_now;
        }

        vTaskDelay(pdMS_TO_TICKS(10));
    }
}

/* ================================================================
 * 任务 3：蜂鸣器 SOS（... --- ... 循环）
 * ================================================================ */
static void BEEP_Task(void *argument)
{
    uint8_t  index;
    uint8_t  on;
    uint16_t duration;

    (void)argument;
    index = 0U;

    for (;;) {
        xSemaphoreTake(g_stateMutex, portMAX_DELAY);
        on = g_state.beepSosOn;
        xSemaphoreGive(g_stateMutex);

        if (on == 0U) {
            BEEP_OFF();
            index = 0U;
            vTaskDelay(pdMS_TO_TICKS(50));
            continue;
        }

        duration = s_sos_seq[index];
        if ((index & 1U) == 0U) {
            BEEP_ON();
        } else {
            BEEP_OFF();
        }

        index++;
        if (index >= SOS_SEQ_LEN) {
            index = 0U;
        }
        vTaskDelay(pdMS_TO_TICKS(duration));
    }
}

/* ================================================================
 * 任务 4：串口命令解析
 *   1 立即读 DHT11   0 暂停自动采集   2 恢复自动采集
 *   l RGB 开关       s 蜂鸣 SOS 开关  + 加速  - 减速
 *   v 查看状态       ? 帮助
 * ================================================================ */
static void UART_Task(void *argument)
{
    char     ch;
    uint8_t  on;
    uint8_t  sos;
    uint8_t  temp;
    uint8_t  humi;
    uint8_t  valid;
    uint32_t period;

    (void)argument;

    RTOS_USART1_SendString("\r\n=== STM32 FreeRTOS (SPL) ready ===\r\n");
    RTOS_USART1_SendString("CMD: 1 DHT  0 pause  2 resume  l RGB  s SOS\r\n");
    RTOS_USART1_SendString("     + faster  - slower  v status  ? help\r\n");

    for (;;) {
        if (xQueueReceive(g_uartQueue, &ch, portMAX_DELAY) != pdTRUE) {
            continue;
        }

        switch (ch) {
            case '1':
                xTaskNotifyGive(g_dhtTask);
                RTOS_USART1_SendString("[CMD] DHT11 read requested\r\n");
                break;

            case '0':
                xSemaphoreTake(g_stateMutex, portMAX_DELAY);
                g_state.autoPrint = 0U;
                xSemaphoreGive(g_stateMutex);
                RTOS_USART1_SendString("[CMD] auto DHT OFF\r\n");
                break;

            case '2':
                xSemaphoreTake(g_stateMutex, portMAX_DELAY);
                g_state.autoPrint = 1U;
                xSemaphoreGive(g_stateMutex);
                RTOS_USART1_SendString("[CMD] auto DHT ON\r\n");
                break;

            case 'l':
            case 'L':
                xSemaphoreTake(g_stateMutex, portMAX_DELAY);
                g_state.ledCycleOn = (uint8_t)!g_state.ledCycleOn;
                on = g_state.ledCycleOn;
                xSemaphoreGive(g_stateMutex);
                RTOS_USART1_Printf("[CMD] RGB cycle %s\r\n", on ? "ON" : "OFF");
                break;

            case 's':
            case 'S':
                xSemaphoreTake(g_stateMutex, portMAX_DELAY);
                g_state.beepSosOn = (uint8_t)!g_state.beepSosOn;
                on = g_state.beepSosOn;
                xSemaphoreGive(g_stateMutex);
                RTOS_USART1_Printf("[CMD] BEEP SOS %s\r\n", on ? "ON" : "OFF");
                break;

            case '+':
                xSemaphoreTake(g_stateMutex, portMAX_DELAY);
                if (g_state.ledPeriodMs > 100U) {
                    g_state.ledPeriodMs -= 50U;
                }
                period = g_state.ledPeriodMs;
                xSemaphoreGive(g_stateMutex);
                RTOS_USART1_Printf("[CMD] RGB period = %lu ms\r\n", (unsigned long)period);
                break;

            case '-':
                xSemaphoreTake(g_stateMutex, portMAX_DELAY);
                if (g_state.ledPeriodMs < 2000U) {
                    g_state.ledPeriodMs += 50U;
                }
                period = g_state.ledPeriodMs;
                xSemaphoreGive(g_stateMutex);
                RTOS_USART1_Printf("[CMD] RGB period = %lu ms\r\n", (unsigned long)period);
                break;

            case 'v':
            case 'V':
                xSemaphoreTake(g_stateMutex, portMAX_DELAY);
                on    = g_state.ledCycleOn;
                sos   = g_state.beepSosOn;
                period = g_state.ledPeriodMs;
                temp  = g_state.temperature;
                humi  = g_state.humidity;
                valid = g_state.dhtValid;
                xSemaphoreGive(g_stateMutex);
                RTOS_USART1_Printf("[STATUS] RGB=%s(%lums) SOS=%u Temp=%uC Humi=%u%% Valid=%u\r\n",
                                   on ? "ON" : "OFF", (unsigned long)period,
                                   (unsigned)sos, (unsigned)temp,
                                   (unsigned)humi, (unsigned)valid);
                break;

            case '?':
                RTOS_USART1_SendString("1 read  0 pause  2 resume  l RGB  s SOS\r\n");
                RTOS_USART1_SendString("+ faster  - slower  v status  ? help\r\n");
                break;

            default:
                RTOS_USART1_Printf("[CMD] unknown: %c\r\n", ch);
                break;
        }
    }
}

/* ================================================================
 * 任务 5：DHT11 采集
 *   自动模式 2 秒一次；收到串口通知立即采集
 *   单总线读取期间挂起调度器，避免任务切换破坏时序
 * ================================================================ */
static void DHT_Task(void *argument)
{
    uint8_t data[5];
    uint8_t ret;
    uint8_t temp;
    uint8_t humi;
    uint8_t autoPrint;

    (void)argument;

    /* 上电后等传感器稳定 */
    vTaskDelay(pdMS_TO_TICKS(DHT_INTERVAL_MS));

    for (;;) {
        xSemaphoreTake(g_stateMutex, portMAX_DELAY);
        autoPrint = g_state.autoPrint;
        xSemaphoreGive(g_stateMutex);

        if (autoPrint != 0U) {
            ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(DHT_INTERVAL_MS));
        } else {
            ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
        }

        vTaskSuspendAll();
        ret = WENDU_Read(data);
        xTaskResumeAll();

        humi = data[0];
        temp = data[2];

        xSemaphoreTake(g_stateMutex, portMAX_DELAY);
        if (ret == WENDU_OK) {
            g_state.humidity    = humi;
            g_state.temperature = temp;
            g_state.dhtValid    = 1U;
        } else {
            g_state.dhtValid    = 0U;
        }
        xSemaphoreGive(g_stateMutex);

        if (ret == WENDU_OK) {
            RTOS_USART1_Printf("[DHT11] Temp=%u C, Humi=%u %%RH\r\n",
                               (unsigned)temp, (unsigned)humi);
        } else {
            RTOS_USART1_Printf("[DHT11] error stage=%u\r\n",
                               (unsigned)WENDU_GetFailStage());
        }
    }
}

/* ================================================================
 * main：初始化外设 -> 创建同步对象 -> 创建任务 -> 启动调度器
 * ================================================================ */
int main(void)
{
    /* 串口中断里调用 FreeRTOS API，优先级分组必须为 4，中断优先级 5 */
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_4);

    Delay_Init();          /* USE_FREERTOS 下初始化 DWT */
    RGB_GPIO_Config();
    KEY_GPIO_Config();
    BEEP_GPIO_Config();
    WENDU_Init();          /* 初始化 DHT11 并使能 DWT */

    g_state.ledCycleOn   = 0U;
    g_state.beepSosOn    = 0U;
    g_state.autoPrint    = 1U;
    g_state.ledPeriodMs  = 500U;
    g_state.temperature  = 0U;
    g_state.humidity     = 0U;
    g_state.dhtValid     = 0U;

    g_stateMutex = xSemaphoreCreateMutex();
    g_uartQueue  = xQueueCreate(16, sizeof(char));
    if ((g_stateMutex == NULL) || (g_uartQueue == NULL)) {
        while (1) {
        }
    }

    /* 队列创建完成后再开启串口中断 */
    RTOS_USART1_Init();

    if (xTaskCreate(LED_Task,  "LED",  128, NULL, 2, NULL) != pdPASS) { while (1) {} }
    if (xTaskCreate(KEY_Task,  "KEY",  128, NULL, 3, NULL) != pdPASS) { while (1) {} }
    if (xTaskCreate(UART_Task, "UART", 256, NULL, 4, NULL) != pdPASS) { while (1) {} }
    if (xTaskCreate(BEEP_Task, "BEEP", 128, NULL, 5, NULL) != pdPASS) { while (1) {} }
    if (xTaskCreate(DHT_Task,  "DHT",  256, NULL, 2, &g_dhtTask) != pdPASS) { while (1) {} }

    vTaskStartScheduler();

    /* 调度器启动失败会落到这里 */
    while (1) {
    }
}
