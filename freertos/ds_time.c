/**
 * @file ds_time.c
 * @brief 时间内核 API 的 FreeRTOS 实现
 * @author wangyan (wangyan@lockin.com)
 * @date 2026-11-28
 *
 * @copyright Copyright (C) 2026 DreamSeek All Rights Reserved.
 *
 * @details
 *     毫秒时间由 FreeRTOS 的节拍计数换算（标准 API, 跨芯片通用）。
 *     CPU 循环计数 ds_cycle_get() 与芯片相关, 由 chip 层实现, 不在本文件。
 */
#include <ds/ds_kernel.h>

/**
 * @brief 取系统启动以来的毫秒数
 * @details
 *     由 FreeRTOS 的节拍计数换算（xTaskGetTickCount, 标准 API, 跨芯片通用）。
 *     自内核启动起单调递增，可用于超时计算与耗时统计；可在中断里调用。
 *     精度为一个系统节拍（1000Hz 时 1 毫秒）。
 * @return [uint64_t] 启动以来的毫秒数
 */
uint64_t ds_uptime_get(void)
{
    return ((uint64_t)xTaskGetTickCount() * 1000ULL) / (uint64_t)configTICK_RATE_HZ;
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
