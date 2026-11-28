/**
 * @file ds_time.c
 * @brief 时间 Core 原语（FreeRTOS/ESP-IDF 后端）
 * @author wangyan (18501916597@163.com)
 * @date 2026-11-28
 *
 * @copyright Copyright (C) 2026 DreamSeek All Rights Reserved.
 */
#include <esp_timer.h>

#include <ds/kernel.h>

uint64_t ds_uptime_get(void)
{
    /* esp_timer 微秒计数换算毫秒（启动以来单调递增） */
    return (uint64_t)(esp_timer_get_time() / 1000LL);
}

uint32_t ds_cycle_get(void)
{
    /* 相对计时用：毫秒截断（诊断/粗略耗时统计） */
    return (uint32_t)(esp_timer_get_time() / 1000LL);
}
