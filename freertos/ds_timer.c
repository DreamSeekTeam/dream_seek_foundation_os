/**
 * @file ds_timer.c
 * @brief 软定时器 Core 原语（FreeRTOS 后端，静态创建）
 * @author wangyan (18501916597@163.com)
 * @date 2026-11-28
 *
 * @copyright Copyright (C) 2026 DreamSeek All Rights Reserved.
 *
 * 回调运行于 FreeRTOS 定时器服务任务（禁止阻塞动作）。
 * FreeRTOS 回调签名（TimerHandle_t）与契约（arg）不同，经三段跳板转发。
 */
#include <ds/kernel.h>
#include <ds/errno.h>

/** 三段跳板：FreeRTOS 回调 -> 契约回调（arg 存于句柄结构） */
static void ds_timer_trampoline(TimerHandle_t handle)
{
    struct ds_timer *timer = (struct ds_timer *)pvTimerGetTimerID(handle);

    if (timer != NULL && timer->cb != NULL) {
        timer->cb(timer->arg);
    }
}

int ds_timer_init(struct ds_timer *timer, ds_timer_cb_t cb, void *arg)
{
    TimerHandle_t handle;

    if (timer == NULL || cb == NULL) {
        return -EINVAL;
    }
    timer->cb = cb;
    timer->arg = arg;
    /* 周期在 start 时确定；此处以 1ms 占位创建（start 经 xTimerChangePeriod 调整），
     * timer_id 存句柄指针供跳板反查 */
    handle = xTimerCreateStatic("ds_timer", pdMS_TO_TICKS(1), pdTRUE,
                                (void *)timer, ds_timer_trampoline,
                                &timer->impl);
    return handle != NULL ? 0 : -ENOMEM;
}

int ds_timer_start(struct ds_timer *timer, ds_timeout_t period_ms,
                   bool reload)
{
    TickType_t ticks;

    if (timer == NULL || period_ms == DS_NO_WAIT) {
        return -EINVAL;
    }
    ticks = pdMS_TO_TICKS(period_ms);
    if (ticks == 0) {
        ticks = 1;
    }
    if (xTimerChangePeriod((TimerHandle_t)&timer->impl, ticks,
                           portMAX_DELAY) != pdPASS) {
        return -EIO;
    }
    return xTimerStart((TimerHandle_t)&timer->impl, portMAX_DELAY) == pdPASS
               ? 0
               : -EIO;
}

int ds_timer_stop(struct ds_timer *timer)
{
    if (timer == NULL) {
        return -EINVAL;
    }
    return xTimerStop((TimerHandle_t)&timer->impl, portMAX_DELAY) == pdPASS
               ? 0
               : -EIO;
}
