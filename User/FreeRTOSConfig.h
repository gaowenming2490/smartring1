#ifndef FREERTOS_CONFIG_H
#define FREERTOS_CONFIG_H

/* ------------------------------------------------------------------
 * FreeRTOSConfig.h —— 适配 STM32F103C8 (Cortex-M3, 72MHz)
 * 内核源码：D:\FreeRTOS-KernelV11.3.3\FreeRTOS-KernelV11.3.3
 * 移植层：portable\RVDS\ARM_CM3  (Keil ARMCC 用)
 * ------------------------------------------------------------------ */

#include "stm32f10x.h"

/* 基础调度配置 */
#define configUSE_PREEMPTION                     1
#define configUSE_PORT_OPTIMISED_TASK_SELECTION  0
#define configUSE_TICKLESS_IDLE                  0
#define configUSE_IDLE_HOOK                      0
#define configUSE_TICK_HOOK                      0
#define configCPU_CLOCK_HZ                       ( SystemCoreClock )
#define configTICK_RATE_HZ                       ( 1000 )
#define configMAX_PRIORITIES                     ( 5 )
#define configMINIMAL_STACK_SIZE                 ( (unsigned short)128 )
#define configTOTAL_HEAP_SIZE                    ( (size_t)( 12 * 1024 ) )
#define configMAX_TASK_NAME_LEN                  ( 16 )
#define configUSE_TRACE_FACILITY                 0
#define configUSE_16_BIT_TICKS                   0
#define configIDLE_SHOULD_YIELD                  1

/* 同步与通信：本工程用到互斥量、队列、任务通知 */
#define configUSE_MUTEXES                        1
#define configUSE_RECURSIVE_MUTEXES              0
#define configUSE_COUNTING_SEMAPHORES            0
#define configUSE_QUEUE_SETS                     0
#define configQUEUE_REGISTRY_SIZE                0
#define configUSE_TASK_NOTIFICATIONS             1
#define configUSE_TIME_SLICING                   1
#define configUSE_NEWLIB_REENTRANT               0
#define configSUPPORT_STATIC_ALLOCATION          0
#define configSUPPORT_DYNAMIC_ALLOCATION         1

/* 软件定时器未使用 */
#define configUSE_TIMERS                         0

/* 运行检查：留 0，避免占用额外 RAM */
#define configCHECK_FOR_STACK_OVERFLOW           0
#define configUSE_MALLOC_FAILED_HOOK             0

/* 断言：失败时关中断并停机 */
#define configASSERT( x )    if ( ( x ) == 0 ) { taskDISABLE_INTERRUPTS(); for ( ;; ); }

/* 中断优先级：Cortex-M3 使用 4 位抢占优先级 */
#define configPRIO_BITS                              4
#define configLIBRARY_LOWEST_INTERRUPT_PRIORITY      15
#define configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY 5
#define configKERNEL_INTERRUPT_PRIORITY \
    ( configLIBRARY_LOWEST_INTERRUPT_PRIORITY << ( 8 - configPRIO_BITS ) )
#define configMAX_SYSCALL_INTERRUPT_PRIORITY \
    ( configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY << ( 8 - configPRIO_BITS ) )

/* ------------------------------------------------------------------
 * 关键：把 FreeRTOS 移植层的异常处理函数映射到启动文件里的符号。
 * startup_stm32f10x_md.s 中这三个 handler 是 [WEAK]，
 * port.c 里的强定义会覆盖它们；bsp_delay.h 中的 SysTick_Handler
 * 已用 USE_FREERTOS 条件编译屏蔽，避免重复定义。
 * ------------------------------------------------------------------ */
#define vPortSVCHandler      SVC_Handler
#define xPortPendSVHandler   PendSV_Handler
#define xPortSysTickHandler  SysTick_Handler

/* 需要的 API */
#define INCLUDE_vTaskPrioritySet                 1
#define INCLUDE_uxTaskPriorityGet                1
#define INCLUDE_vTaskDelete                      1
#define INCLUDE_vTaskSuspend                     1
#define INCLUDE_xTaskDelayUntil                  1
#define INCLUDE_vTaskDelay                       1
#define INCLUDE_xTaskGetSchedulerState           1
#define INCLUDE_xTaskGetCurrentTaskHandle        1
#define INCLUDE_xTaskGetTickCount                1
#define INCLUDE_uxTaskGetStackHighWaterMark      0
#define INCLUDE_eTaskGetState                    0
#define INCLUDE_xTaskAbortDelay                  0
#define INCLUDE_xTaskGetHandle                   0
#define INCLUDE_vTaskCleanUpResources            0

#endif /* FREERTOS_CONFIG_H */
