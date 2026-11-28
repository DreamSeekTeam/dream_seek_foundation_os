/**
 * @file ds_time.c
 * @brief 时间内核 API 的 FreeRTOS 实现
 * @author wangyan (wangyan@lockin.com)
 * @date 2026-11-28
 *
 * @copyright Copyright (C) 2026 DreamSeek All Rights Reserved.
 *
 * @details
 *     毫秒时间取自 SDK 的高精度系统定时器，循环计数取自硬件循环计数器。
 */
#include <esp_cpu.h>
#include <esp_timer.h>

#include <ds/ds_kernel.h>

/* 微秒换算为毫秒的除数 */
#define DS_OS_US_PER_MS 1000LL

/**
 * @brief 取系统启动以来的毫秒数
 * @details
 *     自内核启动起单调递增，可用于超时计算与耗时统计；可在中断里调用。
 * @return [uint64_t] 启动以来的毫秒数
 */
uint64_t ds_uptime_get(void)
{
    return (uint64_t)(esp_timer_get_time() / DS_OS_US_PER_MS);
}

/**
 * @brief 取 CPU 循环计数
 * @details
 *     返回硬件循环计数器的当前值，32 位宽度会回绕，只可比较差值；可在中断里调用。
 * @return [uint32_t] 当前循环计数
 */
uint32_t ds_cycle_get(void)
{
    return (uint32_t)esp_cpu_get_cycle_count();
}

/**
 * @brief 当前线程休眠指定时间
 * @details
 *     让出 CPU，休眠 ms 毫秒后重新进入就绪态。
 * @param [in] ms 休眠时长
 * @return [int] 休眠结果
 *  @retval [0] 成功
 */
int ds_sleep(ds_timeout_t ms)
{
    vTaskDelay(ds_os_ticks(ms));
    return 0;
}
