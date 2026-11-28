/**
 * @file ds_thread.c
 * @brief 线程内核 API 的 FreeRTOS 实现
 * @author wangyan (wangyan@lockin.com)
 * @date 2026-11-28
 *
 * @copyright Copyright (C) 2026 DreamSeek All Rights Reserved.
 *
 * @details
 *     线程经 DS_THREAD_STACK_DEFINE()/DS_THREAD_DEFINE() 静态定义，由 xTaskCreateStatic() 创建。
 *     FreeRTOS 的任务句柄无法反查契约的线程对象，因此用一张登记表记录经 ds_thread_start()
 *     启动的线程，供 ds_current_thread() 查找。
 */
#include <stddef.h>

#include <ds/ds_kernel.h>

/* 线程登记表：登记经 ds_thread_start() 启动的线程 */
static struct ds_thread *s_thread_registry[CONFIG_DS_OS_THREAD_REGISTRY_SIZE];

/* 登记表的访问锁 */
static portMUX_TYPE s_registry_mux = portMUX_INITIALIZER_UNLOCKED;

/**
 * @brief 把线程登记进登记表
 * @details
 *     在临界区内查找空位并登记，登记表已满时返回 -ENOMEM。
 * @param [in] thread 线程句柄
 * @return [int] 登记结果
 *  @retval [0] 成功
 *  @retval [-ENOMEM] 登记表已满
 */
static int ds_os_thread_register(struct ds_thread *thread)
{
    int ret = -ENOMEM;

    taskENTER_CRITICAL(&s_registry_mux);
    for (size_t i = 0; i < CONFIG_DS_OS_THREAD_REGISTRY_SIZE; i++) {
        if (s_thread_registry[i] == NULL) {
            s_thread_registry[i] = thread;
            ret = 0;
            break;
        }
    }
    taskEXIT_CRITICAL(&s_registry_mux);
    return ret;
}

/**
 * @brief 把线程从登记表移除
 * @details
 *     创建失败时回滚登记。
 * @param [in] thread 线程句柄
 * @return [void] 无返回值
 */
static void ds_os_thread_unregister(struct ds_thread *thread)
{
    taskENTER_CRITICAL(&s_registry_mux);
    for (size_t i = 0; i < CONFIG_DS_OS_THREAD_REGISTRY_SIZE; i++) {
        if (s_thread_registry[i] == thread) {
            s_thread_registry[i] = NULL;
            break;
        }
    }
    taskEXIT_CRITICAL(&s_registry_mux);
}

/**
 * @brief 启动静态定义的线程
 * @details
 *     线程对象与栈须经 DS_THREAD_STACK_DEFINE()/DS_THREAD_DEFINE() 静态定义，
 *     启动后进入就绪态，由调度器按其优先级调度。同一个线程对象只可启动一次。
 *     映射后的原生优先级超出可用范围时取最低可用优先级。
 * @param [in] thread 线程句柄
 * @return [int] 启动结果
 *  @retval [0] 成功
 *  @retval [-EINVAL] 句柄为空、线程已启动或缺少栈与入口
 *  @retval [-ENOMEM] 线程登记表已满
 */
int ds_thread_start(struct ds_thread *thread)
{
    configSTACK_DEPTH_TYPE depth;
    UBaseType_t prio;

    if (thread == NULL || thread->handle != NULL || thread->stack == NULL ||
        thread->entry == NULL) {
        return -EINVAL;
    }
    if (ds_os_thread_register(thread) != 0) {
        return -ENOMEM;
    }
    prio = thread->prio;
    if (prio < 1U || prio > DS_OS_PRIO_TOP) {
        prio = 1U;
    }
    depth = (configSTACK_DEPTH_TYPE)thread->words;
    /* 先写入句柄再创建：新线程优先级更高时会在创建过程中立即抢占运行，
     * 线程内经 ds_current_thread() 反查要求句柄已经就绪 */
    thread->handle = (TaskHandle_t)&thread->tcb;
    if (xTaskCreateStatic(thread->entry, thread->name, depth, thread->arg, prio, thread->stack,
                          &thread->tcb) == NULL) {
        thread->handle = NULL;
        ds_os_thread_unregister(thread);
        return -ENOMEM;
    }
    return 0;
}

/**
 * @brief 当前线程休眠指定时间
 * @details
 *     让出 CPU，休眠 ms 毫秒后重新进入就绪态。
 * @param [in] ms 休眠时长
 * @return [int] 休眠结果
 *  @retval [0] 成功
 */
int ds_thread_sleep(ds_timeout_t ms)
{
    vTaskDelay(ds_os_ticks(ms));
    return 0;
}

/**
 * @brief 设置线程名
 * @details
 *     FreeRTOS 没有运行期改名的接口，线程名在创建时给出，本后端不支持该能力。
 * @param [in] thread 线程句柄
 * @param [in] name 线程名
 * @return [int] 设置结果
 *  @retval [-ENOTSUP] 后端不支持运行期改名
 */
int ds_thread_name_set(struct ds_thread *thread, const char *name)
{
    (void)thread;
    (void)name;
    return -ENOTSUP;
}

/**
 * @brief 取当前线程的句柄
 * @details
 *     在登记表中查找原生句柄与当前任务一致的线程；当前线程不是内核 API 创建的线程时返回 NULL。
 * @return [struct ds_thread *] 当前线程句柄；非内核 API 创建的线程返回 NULL
 */
struct ds_thread *ds_current_thread(void)
{
    TaskHandle_t current = xTaskGetCurrentTaskHandle();
    struct ds_thread *found = NULL;

    taskENTER_CRITICAL(&s_registry_mux);
    for (size_t i = 0; i < CONFIG_DS_OS_THREAD_REGISTRY_SIZE; i++) {
        if (s_thread_registry[i] != NULL && s_thread_registry[i]->handle == current) {
            found = s_thread_registry[i];
            break;
        }
    }
    taskEXIT_CRITICAL(&s_registry_mux);
    return found;
}
