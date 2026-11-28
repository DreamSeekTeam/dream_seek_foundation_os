/**
 * @file ds_thread.c
 * @brief 线程 Core 原语（FreeRTOS 后端，静态创建）
 * @author wangyan (18501916597@163.com)
 * @date 2026-11-28
 *
 * @copyright Copyright (C) 2026 DreamSeek All Rights Reserved.
 */
#include <ds/kernel.h>

#include <esp_timer.h>

int ds_thread_start(struct ds_thread *thread)
{
    if (thread == NULL || thread->handle != NULL) {
        return -EINVAL;
    }
    thread->handle = xTaskCreateStatic(thread->entry, thread->name,
                                       (configSTACK_DEPTH_TYPE)thread->words,
                                       thread->arg, thread->prio,
                                       thread->stack, &thread->tcb);
    if (thread->handle == NULL) {
        return -ENOMEM;
    }
    return 0;
}

int ds_thread_sleep(ds_timeout_t ms)
{
    vTaskDelay(pdMS_TO_TICKS(ms));
    return 0;
}

int ds_thread_name_set(struct ds_thread *thread, const char *name)
{
    /* FreeRTOS 无运行期改名 API；PC 任务名在创建时已带，返回不支持 */
    (void)thread;
    (void)name;
    return -ENOTSUP;
}

struct ds_thread *ds_current_thread(void)
{
    /* 静态句柄与原生句柄无反查表；本契约下线程句柄由 DS_THREAD_DEFINE
     * 管理，运行期反查（诊断用）待任务监控扩展实现 */
    return NULL;
}
