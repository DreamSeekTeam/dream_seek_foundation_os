/**
 * @file ds_msgq.c
 * @brief 消息队列 Core 原语（FreeRTOS 后端，静态创建；定长拷贝、FIFO）
 * @author wangyan (18501916597@163.com)
 * @date 2026-11-28
 *
 * @copyright Copyright (C) 2026 DreamSeek All Rights Reserved.
 */
#include <ds/kernel.h>
#include <ds/errno.h>

int ds_msgq_init(struct ds_msgq *msgq, void *buf, size_t msg_count,
                 size_t msg_size)
{
    QueueHandle_t handle;

    if (msgq == NULL || buf == NULL || msg_count == 0 || msg_size == 0) {
        return -EINVAL;
    }
    handle = xQueueCreateStatic((UBaseType_t)msg_count,
                                (UBaseType_t)msg_size, (uint8_t *)buf,
                                &msgq->impl);
    return handle != NULL ? 0 : -ENOMEM;
}

int ds_msgq_put(struct ds_msgq *msgq, const void *msg, ds_timeout_t timeout)
{
    TickType_t ticks;

    if (msgq == NULL || msg == NULL) {
        return -EINVAL;
    }
    ticks = timeout == DS_WAIT_FOREVER ? portMAX_DELAY : pdMS_TO_TICKS(timeout);
    if (xQueueSendToBack((QueueHandle_t)&msgq->impl, msg, ticks) != pdTRUE) {
        return timeout == DS_NO_WAIT ? -EAGAIN : -ETIMEDOUT;
    }
    return 0;
}

int ds_msgq_get(struct ds_msgq *msgq, void *msg, ds_timeout_t timeout)
{
    TickType_t ticks;

    if (msgq == NULL || msg == NULL) {
        return -EINVAL;
    }
    ticks = timeout == DS_WAIT_FOREVER ? portMAX_DELAY : pdMS_TO_TICKS(timeout);
    if (xQueueReceive((QueueHandle_t)&msgq->impl, msg, ticks) != pdTRUE) {
        return timeout == DS_NO_WAIT ? -EAGAIN : -ETIMEDOUT;
    }
    return 0;
}

int ds_msgq_purge(struct ds_msgq *msgq)
{
    if (msgq == NULL) {
        return -EINVAL;
    }
    return xQueueReset((QueueHandle_t)&msgq->impl) == pdPASS ? 0 : -EIO;
}
