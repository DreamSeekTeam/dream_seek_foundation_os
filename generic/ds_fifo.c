/**
 * @file ds_fifo.c
 * @brief 指针先进先出队列的通用实现（只依赖内核 API Core 原语）
 * @author wangyan (wangyan@lockin.com)
 * @date 2026-12-01
 *
 * @copyright Copyright (C) 2026 DreamSeek All Rights Reserved.
 *
 * @details
 *     队列是单链表加计数信号量：入队时在关中断临界区里把数据项排到尾部（中断安全），退出临界区后
 *     释放信号量；出队先取令牌再在临界区里摘除队头。每个数据项对应一个令牌，不会丢项。
 */
#if CONFIG_DS_OS_FIFO

#include <stdbool.h>
#include <stddef.h>

#include <ds/ds_fifo.h>

int ds_fifo_init(struct ds_fifo *fifo)
{
    if (fifo == NULL) {
        return -EINVAL;
    }
    ds_slist_init(&fifo->list);
    return (ds_sem_init(&fifo->sem, 0) == 0) ? 0 : -ENOMEM;
}

int ds_fifo_put(struct ds_fifo *fifo, struct ds_fifo_item *item)
{
    ds_irq_key_t key;

    if ((fifo == NULL) || (item == NULL)) {
        return -EINVAL;
    }
    key = ds_irq_lock();
    ds_slist_push_back(&fifo->list, &item->node);
    ds_irq_unlock(key);

    (void)ds_sem_give(&fifo->sem);
    return 0;
}

struct ds_fifo_item *ds_fifo_get(struct ds_fifo *fifo, ds_timeout_t timeout)
{
    struct ds_slist_node *node;
    ds_irq_key_t key;

    if ((fifo == NULL) || (ds_sem_take(&fifo->sem, timeout) != 0)) {
        return NULL;
    }
    key = ds_irq_lock();
    node = ds_slist_pop_head(&fifo->list);
    ds_irq_unlock(key);
    return (node != NULL) ? DS_SLIST_CONTAINER(node, struct ds_fifo_item, node) : NULL;
}

bool ds_fifo_is_empty(const struct ds_fifo *fifo)
{
    return (fifo == NULL) || ds_slist_is_empty(&fifo->list);
}

#endif /* CONFIG_DS_OS_FIFO */
