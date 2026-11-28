/**
 * @file ds_timer.c
 * @brief 软定时器内核 API 的 FreeRTOS 实现
 * @author wangyan (wangyan@lockin.com)
 * @date 2026-11-28
 *
 * @copyright Copyright (C) 2026 DreamSeek All Rights Reserved.
 *
 * @details
 *     定时器对象经 DS_TIMER_DEFINE 静态定义，由 xTimerCreateStatic() 创建。
 *     FreeRTOS 的回调签名与契约不同，经跳板函数转发；本版内核没有切换单次与周期的公开接口，
 *     定时器一律按周期创建，单次定时在回调返回后由跳板自行停止。
 *     回调运行于定时器服务任务，只允许非阻塞调用。
 */
#include <stddef.h>

#include <ds/ds_kernel.h>

/**
 * @brief 定时器跳板
 * @details
 *     把 FreeRTOS 的到期通知转成契约回调；单次定时在回调返回后停止（在定时器服务任务内，
 *     不等待）。
 * @param [in] handle FreeRTOS 定时器句柄
 * @return [void] 无返回值
 */
static void ds_os_timer_trampoline(TimerHandle_t handle)
{
    struct ds_timer *timer = pvTimerGetTimerID(handle);

    if (timer == NULL || timer->cb == NULL) {
        return;
    }
    timer->cb(timer->arg);
    if (!timer->reload) {
        (void)xTimerStop(handle, 0);
    }
}

/**
 * @brief 初始化软定时器
 * @details
 *     创建按周期重复、尚未启动的定时器；周期在 ds_timer_start() 时指定。
 * @param [in] timer 定时器句柄
 * @param [in] cb 回调函数
 * @param [in] arg 回调参数
 * @return [int] 初始化结果
 *  @retval [0] 成功
 *  @retval [-EINVAL] 参数非法
 *  @retval [-ENOMEM] 创建失败
 */
int ds_timer_init(struct ds_timer *timer, ds_timer_cb_t cb, void *arg)
{
    TimerHandle_t handle;

    if (timer == NULL || cb == NULL) {
        return -EINVAL;
    }
    timer->cb = cb;
    timer->arg = arg;
    timer->reload = true;
    /* 周期先取一个节拍占位；timer id 存句柄指针，供跳板反查 */
    handle = xTimerCreateStatic("ds_timer", 1, pdTRUE, (void *)timer, ds_os_timer_trampoline,
                                &timer->impl);
    return handle != NULL ? 0 : -ENOMEM;
}

/**
 * @brief 启动软定时器
 * @details
 *     设定周期与单次或周期模式后启动定时器，首次到期时刻为当前时间加周期。
 * @param [in] timer 定时器句柄
 * @param [in] period_ms 周期时长，不可为 DS_NO_WAIT
 * @param [in] reload 是否周期重复
 * @return [int] 启动结果
 *  @retval [0] 成功
 *  @retval [-EINVAL] 参数非法
 *  @retval [-EIO] 定时器服务不可用
 */
int ds_timer_start(struct ds_timer *timer, ds_timeout_t period_ms, bool reload)
{
    TimerHandle_t handle;

    if (timer == NULL || period_ms == DS_NO_WAIT) {
        return -EINVAL;
    }
    handle = (TimerHandle_t)&timer->impl;
    timer->reload = reload;
    /* 周期按节拍精确对齐（向上取整）：定时器的周期没有延迟那样的边界误差 */
    if (xTimerChangePeriod(handle, ds_os_ticks_ceil(period_ms), portMAX_DELAY) != pdPASS) {
        return -EIO;
    }
    return xTimerStart(handle, portMAX_DELAY) == pdPASS ? 0 : -EIO;
}

/**
 * @brief 停止软定时器
 * @details
 *     停止后不再到期。
 * @param [in] timer 定时器句柄
 * @return [int] 停止结果
 *  @retval [0] 成功
 *  @retval [-EINVAL] 句柄为空
 *  @retval [-EIO] 定时器服务不可用
 */
int ds_timer_stop(struct ds_timer *timer)
{
    if (timer == NULL) {
        return -EINVAL;
    }
    return xTimerStop((TimerHandle_t)&timer->impl, portMAX_DELAY) == pdPASS ? 0 : -EIO;
}
