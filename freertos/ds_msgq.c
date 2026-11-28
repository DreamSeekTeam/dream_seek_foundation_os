/**
 * @file ds_msgq.c
 * @brief 消息队列内核 API 的 FreeRTOS 实现
 * @author wangyan (wangyan@lockin.com)
 * @date 2026-11-28
 *
 * @copyright Copyright (C) 2026 DreamSeek All Rights Reserved.
 *
 * @details
 *     队列对象经 DS_MSGQ_DEFINE 静态定义，由 xQueueCreateStatic() 创建，缓冲区由调用方提供。
 *     消息定长、拷贝语义、先进先出。ds_msgq_put() 支持在中断里以不等待方式调用。
 */
#include <stddef.h>

#include <ds/ds_kernel.h>

/**
 * @brief 初始化消息队列
 * @details
 *     用调用方提供的缓冲区创建容量为 msg_count 条、每条 msg_size 字节的队列。
 * @param [in] msgq 消息队列句柄
 * @param [in] buf 消息缓冲区
 * @param [in] msg_count 消息条数
 * @param [in] msg_size 单条消息字节数
 * @return [int] 初始化结果
 *  @retval [0] 成功
 *  @retval [-EINVAL] 参数非法
 *  @retval [-ENOMEM] 创建失败
 */
int ds_msgq_init(struct ds_msgq *msgq, void *buf, size_t msg_count, size_t msg_size)
{
    QueueHandle_t handle;

    if (msgq == NULL || buf == NULL || msg_count == 0 || msg_size == 0 ||
        msg_count > 0xFFFFu || msg_size > 0xFFFFu) {
        return -EINVAL;
    }
    handle = xQueueCreateStatic((UBaseType_t)msg_count, (UBaseType_t)msg_size,
                                (uint8_t *)buf, &msgq->impl);
    return handle != NULL ? 0 : -ENOMEM;
}

/**
 * @brief 向消息队列发送消息
 * @details
 *     把 msg 指向的一条消息拷贝入队；队满时按 timeout 等待。在中断里只允许不等待方式，
 *     此时走 FromISR 接口，需要时触发任务切换。
 * @param [in] msgq 消息队列句柄
 * @param [in] msg 消息内容
 * @param [in] timeout 超时时间
 * @return [int] 发送结果
 *  @retval [0] 成功
 *  @retval [-EAGAIN] 不等待且队列已满
 *  @retval [-ETIMEDOUT] 等待超时
 */
int ds_msgq_put(struct ds_msgq *msgq, const void *msg, ds_timeout_t timeout)
{
    BaseType_t higher_woken = pdFALSE;

    if (msgq == NULL || msg == NULL) {
        return -EINVAL;
    }
    if (xPortInIsrContext()) {
        if (timeout != DS_NO_WAIT) {
            return -EINVAL;
        }
        if (xQueueSendToBackFromISR((QueueHandle_t)&msgq->impl, msg, &higher_woken) !=
            pdTRUE) {
            return -EAGAIN;
        }
        portYIELD_FROM_ISR(higher_woken);
        return 0;
    }
    if (xQueueSendToBack((QueueHandle_t)&msgq->impl, msg, ds_os_ticks(timeout)) != pdTRUE) {
        return (timeout == DS_NO_WAIT) ? -EAGAIN : -ETIMEDOUT;
    }
    return 0;
}

/**
 * @brief 从消息队列接收消息
 * @details
 *     取出最早入队的一条消息并拷贝到 msg；队空时按 timeout 等待。
 * @param [in] msgq 消息队列句柄
 * @param [out] msg 接收缓冲区
 * @param [in] timeout 超时时间
 * @return [int] 接收结果
 *  @retval [0] 成功
 *  @retval [-EAGAIN] 不等待且队列为空
 *  @retval [-ETIMEDOUT] 等待超时
 */
int ds_msgq_get(struct ds_msgq *msgq, void *msg, ds_timeout_t timeout)
{
    if (msgq == NULL || msg == NULL) {
        return -EINVAL;
    }
    if (xQueueReceive((QueueHandle_t)&msgq->impl, msg, ds_os_ticks(timeout)) != pdTRUE) {
        return (timeout == DS_NO_WAIT) ? -EAGAIN : -ETIMEDOUT;
    }
    return 0;
}

/**
 * @brief 清空消息队列
 * @details
 *     丢弃队列中已有的全部消息。
 * @param [in] msgq 消息队列句柄
 * @return [int] 清空结果
 *  @retval [0] 成功
 *  @retval [-EINVAL] 句柄为空
 */
int ds_msgq_purge(struct ds_msgq *msgq)
{
    if (msgq == NULL) {
        return -EINVAL;
    }
    return xQueueReset((QueueHandle_t)&msgq->impl) == pdPASS ? 0 : -EIO;
}
