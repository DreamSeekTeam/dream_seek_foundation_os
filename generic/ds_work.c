/**
 * @file ds_work.c
 * @brief 工作项与工作队列的通用实现（只依赖内核 API Core 原语）
 * @author wangyan (wangyan@lockin.com)
 * @date 2026-12-01
 *
 * @copyright Copyright (C) 2026 DreamSeek All Rights Reserved.
 *
 * @details
 *     队列是单链表加计数信号量：提交时在关中断临界区里把工作项排到尾部（中断安全），退出临界区后
 *     释放信号量；队列线程取到令牌后在临界区里摘除队头并解除排队状态，再在任务上下文里执行
 *     handler。排队状态保证同一个工作项不会在队列里出现两次，排队期间再次提交返回 -EBUSY。
 */
#if CONFIG_DS_OS_WORK

#include <stdbool.h>
#include <stddef.h>

#include <ds/ds_work.h>

void ds_work_queue_thread(void *arg)
{
    struct ds_work_queue *queue = arg;
    ds_irq_key_t key;

    for (;;) {
        if (ds_sem_take(&queue->sem, DS_WAIT_FOREVER) != 0) {
            continue;
        }
        key = ds_irq_lock();
        struct ds_slist_node *node = ds_slist_pop_head(&queue->list);
        ds_irq_unlock(key);
        if (node == NULL) {
            /* 没有工作项却拿到了令牌：虚假唤醒，继续等待 */
            continue;
        }
        struct ds_work *work = DS_SLIST_CONTAINER(node, struct ds_work, node);

        /* 执行前解除排队状态：handler 里可以再次提交本工作项 */
        key = ds_irq_lock();
        work->queued = false;
        ds_irq_unlock(key);
        work->handler(work);
    }
}

int ds_work_init(struct ds_work *work, ds_work_handler_t handler)
{
    if ((work == NULL) || (handler == NULL)) {
        return -EINVAL;
    }
    work->node.next = NULL;
    work->handler = handler;
    work->queued = false;
    return 0;
}

int ds_work_queue_init(struct ds_work_queue *queue)
{
    if ((queue == NULL) || (queue->thread == NULL)) {
        return -EINVAL;
    }
    ds_slist_init(&queue->list);
    if (ds_sem_init(&queue->sem, 0) != 0) {
        return -ENOMEM;
    }
    return ds_thread_start(queue->thread);
}

int ds_work_submit(struct ds_work_queue *queue, struct ds_work *work)
{
    ds_irq_key_t key;

    if ((queue == NULL) || (work == NULL)) {
        return -EINVAL;
    }
    key = ds_irq_lock();
    if (work->queued) {
        ds_irq_unlock(key);
        return -EBUSY;
    }
    work->queued = true;
    ds_slist_push_back(&queue->list, &work->node);
    ds_irq_unlock(key);

    (void)ds_sem_give(&queue->sem);
    return 0;
}

#endif /* CONFIG_DS_OS_WORK */
