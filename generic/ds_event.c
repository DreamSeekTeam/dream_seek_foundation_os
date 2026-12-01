/**
 * @file ds_event.c
 * @brief 事件对象的通用实现（只依赖内核 API Core 原语）
 * @author wangyan (wangyan@lockin.com)
 * @date 2026-12-01
 *
 * @copyright Copyright (C) 2026 DreamSeek All Rights Reserved.
 *
 * @details
 *     事件位与等待者槽位用关中断临界区保护，投递可在中断里进行。临界区里只做位运算与标记，
 *     信号量的释放放在退出临界区之后（内核接口不能在临界区里调用）。
 *     等待者以槽位里的结果为准：投递时事件位已经交给它并清除，与它何时被调度无关。
 *     等待者超时退出后投递方可能还会给这个槽位补一次释放（迟到的令牌），所以槽位重新占用前
 *     先清掉残留令牌，等待过程也允许被虚假唤醒后继续等待。
 */
#if CONFIG_DS_OS_EVENT

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include <ds/ds_event.h>

/* 等待者槽位表的大小 */
#define DS_EVENT_WAITER_COUNT (sizeof(((struct ds_event *)0)->waiters) / sizeof(((struct ds_event *)0)->waiters[0]))

/**
 * @brief 判断事件位是否满足等待条件
 * @param [in] waiter 等待者槽位
 * @param [in] bits 当前事件位
 * @return [bool] 满足时返回 true
 */
static bool ds_event_satisfied(const struct ds_event_waiter *waiter, uint32_t bits)
{
    return waiter->all ? ((bits & waiter->mask) == waiter->mask) : ((bits & waiter->mask) != 0);
}

/**
 * @brief 占用一个空闲槽位
 * @details
 *     调用方持有临界区。
 * @param [in] event 事件句柄
 * @return [struct ds_event_waiter *] 槽位，没有空闲槽位时返回 NULL
 */
static struct ds_event_waiter *ds_event_acquire_slot(struct ds_event *event)
{
    for (size_t i = 0; i < DS_EVENT_WAITER_COUNT; i++) {
        if (!event->waiters[i].used) {
            event->waiters[i].used = true;
            return &event->waiters[i];
        }
    }
    return NULL;
}

int ds_event_init(struct ds_event *event)
{
    int ret = 0;

    if (event == NULL) {
        return -EINVAL;
    }
    for (size_t i = 0; i < DS_EVENT_WAITER_COUNT; i++) {
        struct ds_event_waiter *waiter = &event->waiters[i];

        waiter->used = false;
        waiter->fired = false;
        waiter->all = false;
        waiter->mask = 0;
        waiter->result = 0;
        if (ret == 0) {
            ret = (ds_sem_init(&waiter->sem, 0) == 0) ? 0 : -ENOMEM;
        }
    }
    event->bits = 0;
    return ret;
}

int ds_event_post(struct ds_event *event, uint32_t bits)
{
    struct ds_event_waiter *pending[DS_EVENT_WAITER_COUNT];
    size_t pending_count = 0;
    uint32_t delivered = 0;
    ds_irq_key_t key;

    if ((event == NULL) || (bits == 0)) {
        return -EINVAL;
    }
    key = ds_irq_lock();
    event->bits |= bits;
    for (size_t i = 0; i < DS_EVENT_WAITER_COUNT; i++) {
        struct ds_event_waiter *waiter = &event->waiters[i];

        if (waiter->used && !waiter->fired && ds_event_satisfied(waiter, event->bits)) {
            waiter->result = event->bits & waiter->mask;
            waiter->fired = true;
            delivered |= waiter->result;
            pending[pending_count++] = waiter;
        }
    }
    /* 交给等待者的事件位从事件里清掉；没有等待者的位保持置位 */
    event->bits &= ~delivered;
    ds_irq_unlock(key);

    for (size_t i = 0; i < pending_count; i++) {
        (void)ds_sem_give(&pending[i]->sem);
    }
    return 0;
}

int ds_event_clear(struct ds_event *event, uint32_t bits)
{
    ds_irq_key_t key;

    if (event == NULL) {
        return -EINVAL;
    }
    key = ds_irq_lock();
    event->bits &= ~bits;
    ds_irq_unlock(key);
    return 0;
}

uint32_t ds_event_get(const struct ds_event *event)
{
    return (event != NULL) ? event->bits : 0;
}

/**
 * @brief 等待事件位的公共流程
 * @param [in] event 事件句柄
 * @param [in] bits 等待的事件位
 * @param [out] received 取走的事件位，可为 NULL
 * @param [in] timeout 超时时间
 * @param [in] all 为真时等待全部位，为假时等待任意一位
 * @return [int] 等待结果
 *  @retval [0] 成功
 *  @retval [-EINVAL] 句柄为空或事件位为 0
 *  @retval [-EAGAIN] 不等待且条件不满足
 *  @retval [-ETIMEDOUT] 等待超时
 *  @retval [-ENOMEM] 等待者槽位已满
 */
static int ds_event_wait_common(struct ds_event *event, uint32_t bits, uint32_t *received,
                                ds_timeout_t timeout, bool all)
{
    struct ds_event_waiter *waiter;
    uint64_t deadline = 0;
    uint32_t result;
    bool timed = (timeout != DS_NO_WAIT) && (timeout != DS_WAIT_FOREVER);
    ds_irq_key_t key;

    if ((event == NULL) || (bits == 0)) {
        return -EINVAL;
    }
    if (timed) {
        deadline = ds_uptime_get() + timeout;
    }

    /* 已经满足：直接取走 */
    key = ds_irq_lock();
    result = all ? (((event->bits & bits) == bits) ? bits : 0) : (event->bits & bits);
    if (result != 0) {
        event->bits &= ~result;
        ds_irq_unlock(key);
        if (received != NULL) {
            *received = result;
        }
        return 0;
    }
    if (timeout == DS_NO_WAIT) {
        ds_irq_unlock(key);
        return -EAGAIN;
    }
    waiter = ds_event_acquire_slot(event);
    if (waiter == NULL) {
        ds_irq_unlock(key);
        return -ENOMEM;
    }
    waiter->mask = bits;
    waiter->all = all;
    waiter->fired = false;
    waiter->result = 0;
    ds_irq_unlock(key);

    /* 清掉上一个等待者留下的迟到令牌 */
    (void)ds_sem_take(&waiter->sem, DS_NO_WAIT);

    for (;;) {
        if (timed) {
            uint64_t now = ds_uptime_get();

            if (now >= deadline) {
                break;
            }
            (void)ds_sem_take(&waiter->sem, (ds_timeout_t)(deadline - now));
        } else {
            (void)ds_sem_take(&waiter->sem, timeout);
        }

        key = ds_irq_lock();
        if (waiter->fired) {
            result = waiter->result;
            waiter->used = false;
            ds_irq_unlock(key);
            if (received != NULL) {
                *received = result;
            }
            return 0;
        }
        ds_irq_unlock(key);
    }

    /* 超时：投递方可能恰好在最后一次等待期间置位，退出前再看一次 */
    key = ds_irq_lock();
    if (waiter->fired) {
        result = waiter->result;
        waiter->used = false;
        ds_irq_unlock(key);
        if (received != NULL) {
            *received = result;
        }
        return 0;
    }
    waiter->used = false;
    ds_irq_unlock(key);
    return -ETIMEDOUT;
}

int ds_event_wait(struct ds_event *event, uint32_t bits, uint32_t *received, ds_timeout_t timeout)
{
    return ds_event_wait_common(event, bits, received, timeout, false);
}

int ds_event_wait_all(struct ds_event *event, uint32_t bits, ds_timeout_t timeout)
{
    return ds_event_wait_common(event, bits, NULL, timeout, true);
}

#endif /* CONFIG_DS_OS_EVENT */
