/**
 * @file ds_sem.c
 * @brief 信号量 Core 原语（FreeRTOS 后端，静态创建）
 * @author wangyan (18501916597@163.com)
 * @date 2026-11-28
 *
 * @copyright Copyright (C) 2026 DreamSeek All Rights Reserved.
 */
#include <ds/kernel.h>
#include <ds/errno.h>

int ds_sem_init(struct ds_sem *sem, unsigned int initial)
{
    SemaphoreHandle_t handle;

    if (sem == NULL) {
        return -EINVAL;
    }
    handle = xSemaphoreCreateCountingStatic(0xFFFFu, initial, &sem->impl);
    return handle != NULL ? 0 : -ENOMEM;
}

int ds_sem_give(struct ds_sem *sem)
{
    if (sem == NULL) {
        return -EINVAL;
    }
    /* 中断/线程均可（由 FreeRTOS 调度语义保证） */
    return xSemaphoreGive((SemaphoreHandle_t)&sem->impl) == pdTRUE ? 0 : -EIO;
}

int ds_sem_take(struct ds_sem *sem, ds_timeout_t timeout)
{
    TickType_t ticks;

    if (sem == NULL) {
        return -EINVAL;
    }
    ticks = timeout == DS_WAIT_FOREVER ? portMAX_DELAY : pdMS_TO_TICKS(timeout);
    if (xSemaphoreTake((SemaphoreHandle_t)&sem->impl, ticks) != pdTRUE) {
        return timeout == DS_NO_WAIT ? -EAGAIN : -ETIMEDOUT;
    }
    return 0;
}
