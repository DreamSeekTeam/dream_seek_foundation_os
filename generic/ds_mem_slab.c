/**
 * @file ds_mem_slab.c
 * @brief 内存块池的通用实现（只依赖内核 API Core 原语）
 * @author wangyan (wangyan@lockin.com)
 * @date 2026-12-01
 *
 * @copyright Copyright (C) 2026 DreamSeek All Rights Reserved.
 *
 * @details
 *     存储区按块划分，每块前面有一个块头：空闲时块头的节点串在空闲链表里，分配后块头记录分配状态。
 *     空闲链表用关中断临界区保护，空闲块数用计数信号量统计：分配先取令牌再在临界区里摘除
 *     空闲块；归还时在临界区里校验并放回链表，退出临界区后释放令牌（中断安全）。
 *     校验依据块头的分配状态，能识别重复释放与不属于本池的指针。
 */
#if CONFIG_DS_OS_MEM_SLAB

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include <ds/ds_mem_slab.h>

/* 存储区里每块占用的字节数（块头加向上取整的块大小） */
static size_t ds_mem_slab_stride(const struct ds_mem_slab *slab)
{
    return sizeof(struct ds_mem_slab_block) + DS_MEM_SLAB_ROUND(slab->block_size);
}

/**
 * @brief 由用户块指针找到块头
 * @details
 *     指针必须落在存储区的某个块的起始位置上。
 * @param [in] slab 内存块池句柄
 * @param [in] block 用户块指针
 * @return [struct ds_mem_slab_block *] 块头，指针不属于本池时返回 NULL
 */
static struct ds_mem_slab_block *ds_mem_slab_block_of(struct ds_mem_slab *slab, void *block)
{
    uintptr_t base = (uintptr_t)slab->buffer;
    uintptr_t ptr = (uintptr_t)block;
    uintptr_t first = base + sizeof(struct ds_mem_slab_block);
    size_t stride = ds_mem_slab_stride(slab);
    size_t offset;

    if ((ptr < first) || ((ptr - first) % stride != 0)) {
        return NULL;
    }
    offset = (size_t)(ptr - first) / stride;
    if (offset >= slab->block_count) {
        return NULL;
    }
    return (struct ds_mem_slab_block *)(ptr - sizeof(struct ds_mem_slab_block));
}

int ds_mem_slab_init(struct ds_mem_slab *slab)
{
    size_t stride;

    if ((slab == NULL) || (slab->block_size == 0) || (slab->block_count == 0)) {
        return -EINVAL;
    }
    stride = ds_mem_slab_stride(slab);
    ds_slist_init(&slab->free_list);
    for (size_t i = 0; i < slab->block_count; i++) {
        struct ds_mem_slab_block *block = (struct ds_mem_slab_block *)(slab->buffer + (i * stride));

        block->allocated = false;
        ds_slist_push_back(&slab->free_list, &block->node);
    }
    return (ds_sem_init(&slab->sem, (unsigned int)slab->block_count) == 0) ? 0 : -ENOMEM;
}

int ds_mem_slab_alloc(struct ds_mem_slab *slab, void **block, ds_timeout_t timeout)
{
    struct ds_mem_slab_block *header;
    struct ds_slist_node *node;
    int ret;
    ds_irq_key_t key;

    if ((slab == NULL) || (block == NULL)) {
        return -EINVAL;
    }
    ret = ds_sem_take(&slab->sem, timeout);
    if (ret == -EAGAIN) {
        return -EAGAIN;
    }
    if (ret == -ETIMEDOUT) {
        return -ENOMEM;
    }
    if (ret != 0) {
        return ret;
    }
    key = ds_irq_lock();
    node = ds_slist_pop_head(&slab->free_list);
    ds_irq_unlock(key);
    if (node == NULL) {
        (void)ds_sem_give(&slab->sem);
        return -ENOMEM;
    }
    header = DS_SLIST_CONTAINER(node, struct ds_mem_slab_block, node);
    header->allocated = true;
    *block = (void *)(header + 1);
    return 0;
}

int ds_mem_slab_free(struct ds_mem_slab *slab, void *block)
{
    struct ds_mem_slab_block *header;
    ds_irq_key_t key;

    if (slab == NULL) {
        return -EINVAL;
    }
    key = ds_irq_lock();
    header = ds_mem_slab_block_of(slab, block);
    if ((header == NULL) || !header->allocated) {
        ds_irq_unlock(key);
        return -EINVAL;
    }
    header->allocated = false;
    ds_slist_push_back(&slab->free_list, &header->node);
    ds_irq_unlock(key);

    (void)ds_sem_give(&slab->sem);
    return 0;
}

#endif /* CONFIG_DS_OS_MEM_SLAB */
