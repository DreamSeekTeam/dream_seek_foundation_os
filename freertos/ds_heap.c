/**
 * @file ds_heap.c
 * @brief 堆 Core 原语（FreeRTOS/ESP-IDF 后端）
 * @author wangyan (18501916597@163.com)
 * @date 2026-11-28
 *
 * @copyright Copyright (C) 2026 DreamSeek All Rights Reserved.
 *
 * ESP-IDF 的 malloc/free 本身线程安全且路由到默认堆（heap_caps）；
 * 多堆能力（heap_caps 指定）属后端扩展，不进契约。
 */
#include <stdlib.h>
#include <ds/kernel.h>

void *ds_malloc(size_t size)
{
    return malloc(size);
}

void *ds_calloc(size_t nmemb, size_t size)
{
    return calloc(nmemb, size);
}

void *ds_realloc(void *ptr, size_t size)
{
    return realloc(ptr, size);
}

void ds_free(void *ptr)
{
    free(ptr);
}
