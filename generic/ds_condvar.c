/**
 * @file ds_condvar.c
 * @brief 条件变量的通用实现（只依赖内核 API Core 原语）
 * @author wangyan (wangyan@lockin.com)
 * @date 2026-12-01
 *
 * @copyright Copyright (C) 2026 DreamSeek All Rights Reserved.
 *
 * @details
 *     用一个计数信号量传递唤醒令牌、一个内部互斥锁保护等待者计数：signal 在内部锁里递减计数并
 *     释放令牌，等待者在内部锁里登记计数，所以不会丢唤醒。等待超时的线程在内部锁里撤回登记：
 *     若此时已有令牌（唤醒刚好到达）就按被唤醒处理，否则递减计数。被唤醒的线程在重新持有
 *     调用方的互斥锁之后才返回，调用方要重新检查条件（Mesa 语义）。
 */
#if CONFIG_DS_OS_CONDVAR

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include <ds/ds_condvar.h>

int ds_condvar_init(struct ds_condvar *condvar)
{
    int ret;

    if (condvar == NULL) {
        return -EINVAL;
    }
    condvar->waiters = 0;
    if (ds_sem_init(&condvar->sem, 0) != 0) {
        return -ENOMEM;
    }
    ret = ds_mutex_init(&condvar->lock);
    return (ret == 0) ? 0 : -ENOMEM;
}

int ds_condvar_wait(struct ds_condvar *condvar, struct ds_mutex *mutex, ds_timeout_t timeout)
{
    int ret;

    if ((condvar == NULL) || (mutex == NULL) || (timeout == DS_NO_WAIT)) {
        return -EINVAL;
    }
    (void)ds_mutex_lock(&condvar->lock, DS_WAIT_FOREVER);
    condvar->waiters++;
    (void)ds_mutex_unlock(&condvar->lock);

    /* 登记之后才释放调用方的锁：条件改变方持锁 signal 时一定能看到本等待者 */
    (void)ds_mutex_unlock(mutex);
    ret = ds_sem_take(&condvar->sem, timeout);
    if (ret != 0) {
        (void)ds_mutex_lock(&condvar->lock, DS_WAIT_FOREVER);
        if (ds_sem_take(&condvar->sem, DS_NO_WAIT) == 0) {
            /* 唤醒在超时的同一时刻到达：令牌已被本线程取走，按被唤醒处理 */
            ret = 0;
        } else if (condvar->waiters > 0) {
            condvar->waiters--;
        }
        (void)ds_mutex_unlock(&condvar->lock);
    }
    (void)ds_mutex_lock(mutex, DS_WAIT_FOREVER);
    return ret;
}

/**
 * @brief 唤醒等待者
 * @param [in] condvar 条件变量句柄
 * @param [in] all 为真时唤醒全部等待者，为假时只唤醒一个
 * @return [int] 唤醒结果
 *  @retval [0] 成功
 *  @retval [-EINVAL] 句柄为空
 */
static int ds_condvar_wake(struct ds_condvar *condvar, bool all)
{
    uint32_t count;

    if (condvar == NULL) {
        return -EINVAL;
    }
    (void)ds_mutex_lock(&condvar->lock, DS_WAIT_FOREVER);
    count = all ? condvar->waiters : ((condvar->waiters > 0) ? 1u : 0u);
    condvar->waiters -= count;
    for (uint32_t i = 0; i < count; i++) {
        (void)ds_sem_give(&condvar->sem);
    }
    (void)ds_mutex_unlock(&condvar->lock);
    return 0;
}

int ds_condvar_signal(struct ds_condvar *condvar)
{
    return ds_condvar_wake(condvar, false);
}

int ds_condvar_broadcast(struct ds_condvar *condvar)
{
    return ds_condvar_wake(condvar, true);
}

#endif /* CONFIG_DS_OS_CONDVAR */
