/**
 * @file ds_mutex.c
 * @brief 互斥锁 Core 原语（FreeRTOS 后端，静态创建；不可递归）
 * @author wangyan (18501916597@163.com)
 * @date 2026-11-28
 *
 * @copyright Copyright (C) 2026 DreamSeek All Rights Reserved.
 */
#include <ds/kernel.h>
#include <ds/errno.h>

int ds_mutex_init(struct ds_mutex *mutex)
{
    SemaphoreHandle_t handle;

    if (mutex == NULL) {
        return -EINVAL;
    }
    handle = xSemaphoreCreateMutexStatic(&mutex->impl);
    return handle != NULL ? 0 : -ENOMEM;
}

int ds_mutex_lock(struct ds_mutex *mutex, ds_timeout_t timeout)
{
    TickType_t ticks;

    if (mutex == NULL) {
        return -EINVAL;
    }
    ticks = timeout == DS_WAIT_FOREVER ? portMAX_DELAY : pdMS_TO_TICKS(timeout);
    if (xSemaphoreTake((SemaphoreHandle_t)&mutex->impl, ticks) != pdTRUE) {
        return timeout == DS_NO_WAIT ? -EAGAIN : -ETIMEDOUT;
    }
    return 0;
}

int ds_mutex_unlock(struct ds_mutex *mutex)
{
    if (mutex == NULL) {
        return -EINVAL;
    }
    return xSemaphoreGive((SemaphoreHandle_t)&mutex->impl) == pdTRUE ? 0
                                                                     : -EIO;
}
