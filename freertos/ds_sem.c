/**
 * @file ds_sem.c
 * @brief 信号量内核 API 的 FreeRTOS 实现
 * @author wangyan (wangyan@lockin.com)
 * @date 2026-11-28
 *
 * @copyright Copyright (C) 2026 DreamSeek All Rights Reserved.
 *
 * @details
 *     信号量对象经 DS_SEM_DEFINE 静态定义，由 xSemaphoreCreateCountingStatic() 创建；
 *     初始计数为 1 时等同二值信号量。ds_sem_give() 支持在中断里调用。
 */
#include <stddef.h>

#include <ds/ds_kernel.h>

/* 计数信号量的最大计数值 */
#define DS_OS_SEM_COUNT_MAX 0xFFFFu

/**
 * @brief 初始化信号量
 * @details
 *     按初始计数创建计数信号量；initial 大于最大计数时返回 -EINVAL。
 * @param [in] sem 信号量句柄
 * @param [in] initial 初始计数值
 * @return [int] 初始化结果
 *  @retval [0] 成功
 *  @retval [-EINVAL] 句柄为空或初始计数超出范围
 *  @retval [-ENOMEM] 创建失败
 */
int ds_sem_init(struct ds_sem *sem, unsigned int initial)
{
    SemaphoreHandle_t handle;

    if (sem == NULL || initial > DS_OS_SEM_COUNT_MAX) {
        return -EINVAL;
    }
    handle = xSemaphoreCreateCountingStatic((UBaseType_t)DS_OS_SEM_COUNT_MAX,
                                           (UBaseType_t)initial, &sem->impl);
    return handle != NULL ? 0 : -ENOMEM;
}

/**
 * @brief 释放信号量
 * @details
 *     计数加一并唤醒等待者。在中断里调用时走 FromISR 接口，需要时触发任务切换。
 * @param [in] sem 信号量句柄
 * @return [int] 释放结果
 *  @retval [0] 成功
 *  @retval [-EINVAL] 句柄为空
 *  @retval [-EIO] 计数已达上限
 */
int ds_sem_give(struct ds_sem *sem)
{
    BaseType_t higher_woken = pdFALSE;

    if (sem == NULL) {
        return -EINVAL;
    }
    if (xPortInIsrContext()) {
        if (xSemaphoreGiveFromISR((SemaphoreHandle_t)&sem->impl, &higher_woken) != pdTRUE) {
            return -EIO;
        }
        portYIELD_FROM_ISR(higher_woken);
        return 0;
    }
    return xSemaphoreGive((SemaphoreHandle_t)&sem->impl) == pdTRUE ? 0 : -EIO;
}

/**
 * @brief 获取信号量
 * @details
 *     计数减一；计数为 0 时按 timeout 等待。
 * @param [in] sem 信号量句柄
 * @param [in] timeout 超时时间
 * @return [int] 获取结果
 *  @retval [0] 成功
 *  @retval [-EAGAIN] 不等待且信号量不可用
 *  @retval [-ETIMEDOUT] 等待超时
 */
int ds_sem_take(struct ds_sem *sem, ds_timeout_t timeout)
{
    if (sem == NULL) {
        return -EINVAL;
    }
    if (xSemaphoreTake((SemaphoreHandle_t)&sem->impl, ds_os_ticks(timeout)) != pdTRUE) {
        return (timeout == DS_NO_WAIT) ? -EAGAIN : -ETIMEDOUT;
    }
    return 0;
}
