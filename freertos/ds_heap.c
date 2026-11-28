/**
 * @file ds_heap.c
 * @brief 堆内核 API 的 FreeRTOS 实现
 * @author wangyan (wangyan@lockin.com)
 * @date 2026-11-28
 *
 * @copyright Copyright (C) 2026 DreamSeek All Rights Reserved.
 *
 * @details
 *     统一走 SDK 的 malloc 系列：该系列自身线程安全，并按内存能力路由到默认堆。
 *     按内存能力指定堆属后端扩展，不进契约。
 */
#include <stdlib.h>

#include <ds/ds_kernel.h>

/**
 * @brief 分配内存
 * @details
 *     从默认堆分配 size 字节，内容未初始化。
 * @param [in] size 字节数
 * @return [void *] 内存地址；失败返回 NULL
 */
void *ds_malloc(size_t size)
{
    return malloc(size);
}

/**
 * @brief 分配清零内存
 * @details
 *     从默认堆分配 nmemb 乘 size 字节并清零。
 * @param [in] nmemb 元素个数
 * @param [in] size 单个元素字节数
 * @return [void *] 内存地址；失败返回 NULL
 */
void *ds_calloc(size_t nmemb, size_t size)
{
    return calloc(nmemb, size);
}

/**
 * @brief 重新分配内存
 * @details
 *     调整已分配内存的大小，内容在新旧大小的较小范围内保持不变。
 * @param [in] ptr 原内存地址，可为 NULL
 * @param [in] size 新的字节数
 * @return [void *] 新内存地址；失败返回 NULL 且原内存不变
 */
void *ds_realloc(void *ptr, size_t size)
{
    return realloc(ptr, size);
}

/**
 * @brief 释放内存
 * @details
 *     归还由内核 API 分配的内存；ptr 为 NULL 时不做任何事。
 * @param [in] ptr 内存地址
 * @return [void] 无返回值
 */
void ds_free(void *ptr)
{
    free(ptr);
}
