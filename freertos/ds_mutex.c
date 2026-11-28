/**
 * @file ds_mutex.c
 * @brief 互斥锁内核 API 的 FreeRTOS 实现
 * @author wangyan (wangyan@lockin.com)
 * @date 2026-11-28
 *
 * @copyright Copyright (C) 2026 DreamSeek All Rights Reserved.
 *
 * @details
 *     互斥锁对象经 DS_MUTEX_DEFINE 静态定义，由 xSemaphoreCreateMutexStatic() 创建。
 *     FreeRTOS 的互斥锁带优先级继承，不可在中断里使用。
 */
#include <stddef.h>

#include <ds/ds_kernel.h>

/**
 * @brief 初始化互斥锁
 * @details
 *     创建带优先级继承、不可递归的互斥锁。
 * @param [in] mutex 互斥锁句柄
 * @return [int] 初始化结果
 *  @retval [0] 成功
 *  @retval [-EINVAL] 句柄为空
 *  @retval [-ENOMEM] 创建失败
 */
int ds_mutex_init(struct ds_mutex *mutex)
{
    SemaphoreHandle_t handle;

    if (mutex == NULL) {
        return -EINVAL;
    }
    handle = xSemaphoreCreateMutexStatic(&mutex->impl);
    return handle != NULL ? 0 : -ENOMEM;
}

/**
 * @brief 加锁
 * @details
 *     锁被占用时按 timeout 等待，期间持有者的优先级被继承。
 * @param [in] mutex 互斥锁句柄
 * @param [in] timeout 超时时间
 * @return [int] 加锁结果
 *  @retval [0] 成功
 *  @retval [-EAGAIN] 不等待且锁被占用
 *  @retval [-ETIMEDOUT] 等待超时
 */
int ds_mutex_lock(struct ds_mutex *mutex, ds_timeout_t timeout)
{
    if (mutex == NULL) {
        return -EINVAL;
    }
    if (xSemaphoreTake((SemaphoreHandle_t)&mutex->impl, ds_os_ticks(timeout)) != pdTRUE) {
        return (timeout == DS_NO_WAIT) ? -EAGAIN : -ETIMEDOUT;
    }
    return 0;
}

/**
 * @brief 解锁
 * @details
 *     仅持锁者可调用，非持锁者解锁失败。
 * @param [in] mutex 互斥锁句柄
 * @return [int] 解锁结果
 *  @retval [0] 成功
 *  @retval [-EINVAL] 句柄为空
 *  @retval [-EIO] 当前线程不是持锁者
 */
int ds_mutex_unlock(struct ds_mutex *mutex)
{
    if (mutex == NULL) {
        return -EINVAL;
    }
    return xSemaphoreGive((SemaphoreHandle_t)&mutex->impl) == pdTRUE ? 0 : -EIO;
}
