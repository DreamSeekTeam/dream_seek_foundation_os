/**
 * @file ds_os_kernel.h
 * @brief 内核 API 的 FreeRTOS 后端注入：句柄布局与静态定义宏
 * @author wangyan (wangyan@lockin.com)
 * @date 2026-11-28
 *
 * @copyright Copyright (C) 2026 DreamSeek All Rights Reserved.
 *
 * @details
 *     本头由 ds/ds_kernel.h 在末尾引入，把句柄布局（struct ds_thread 等）与静态定义宏
 *     （DS_THREAD_STACK_DEFINE 等）注入契约；业务代码不直接包含本头。
 *     FreeRTOS 后端针对厂商 SDK 的配置段（见 adapter 设计 4.1 节）：
 *      1. 对象一律静态创建，要求 SDK 开启静态分配；
 *      2. 软定时器依赖 SDK 的定时器服务；
 *      3. 栈以字节为单位书写，内部换算为 StackType_t 的字数；
 *      4. 超时以毫秒书写，内部换算为节拍；
 *      5. 优先级按契约的相对等级反向映射到 FreeRTOS 的数值越大优先级越高。
 *     对 SDK 的硬性要求写成编译期断言。
 */
#ifndef DS_OS_KERNEL_H_
#define DS_OS_KERNEL_H_

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include <ds/ds_kernel.h>

#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <freertos/semphr.h>
#include <freertos/task.h>
#include <freertos/timers.h>

/* SDK 硬性要求：对象一律静态创建 */
_Static_assert(configSUPPORT_STATIC_ALLOCATION == 1,
               "DreamSeek 内核 API 要求 SDK 开启 configSUPPORT_STATIC_ALLOCATION");

/* SDK 硬性要求：软定时器依赖定时器服务任务 */
_Static_assert(configUSE_TIMERS == 1, "DreamSeek 内核 API 要求 SDK 开启 configUSE_TIMERS");

/* FreeRTOS 可用的最高任务优先级：最高一档留给 SDK 的系统任务 */
#define DS_OS_PRIO_TOP (configMAX_PRIORITIES - 2)

/* 契约优先级到 FreeRTOS 优先级的映射：契约数值越小优先级越高，FreeRTOS 相反 */
#define DS_OS_PRIO_MAP(ds_prio) ((UBaseType_t)(DS_OS_PRIO_TOP - (ds_prio)))

/**
 * @brief 线程句柄
 * @details
 *     线程对象与栈经 DS_THREAD_STACK_DEFINE()/DS_THREAD_DEFINE() 静态定义，
 *     由 ds_thread_start() 启动一次。
 */
struct ds_thread {
    StaticTask_t tcb; /* 任务控制块，创建时就地使用 */
    StackType_t *stack; /* 栈缓冲 */
    uint32_t words; /* 栈长度，单位 StackType_t */
    ds_thread_entry_t entry; /* 线程入口 */
    void *arg; /* 入口参数 */
    UBaseType_t prio; /* FreeRTOS 原生优先级 */
    TaskHandle_t handle; /* 原生任务句柄，未启动时为 NULL */
    const char *name; /* 线程名 */
};

/* 信号量句柄 */
struct ds_sem {
    StaticSemaphore_t impl; /* FreeRTOS 静态信号量存储 */
};

/* 互斥锁句柄 */
struct ds_mutex {
    StaticSemaphore_t impl; /* FreeRTOS 静态互斥锁存储 */
};

/* 消息队列句柄 */
struct ds_msgq {
    StaticQueue_t impl; /* FreeRTOS 静态队列存储 */
};

/* 软定时器句柄 */
struct ds_timer {
    StaticTimer_t impl; /* FreeRTOS 静态定时器存储 */
    ds_timer_cb_t cb; /* 到期回调 */
    void *arg; /* 回调参数 */
    bool reload; /* 为真时周期重复，为假时到期一次后停止 */
};

/**
 * @brief 毫秒换算为节拍
 * @details
 *     永久等待换算为 portMAX_DELAY；不足一个节拍的时长取一个节拍，保证有限等待总会到期。
 * @param [in] ms 毫秒数
 * @return [TickType_t] 节拍数
 */
static inline TickType_t ds_os_ticks(ds_timeout_t ms)
{
    TickType_t ticks;

    if (ms == DS_WAIT_FOREVER) {
        return portMAX_DELAY;
    }
    ticks = pdMS_TO_TICKS(ms);
    return (ticks == 0) ? 1 : ticks;
}

/* 静态定义线程栈：bytes 为字节数，按 FreeRTOS 的对齐要求对齐 */
#define DS_THREAD_STACK_DEFINE(name, bytes)                                            \
    static StackType_t name[(((bytes) + sizeof(StackType_t) - 1U) /                   \
                             sizeof(StackType_t))]                                    \
        __attribute__((aligned(portBYTE_ALIGNMENT)))

/*
 * 静态定义线程：obj_name 为对象名，stack_name 为 DS_THREAD_STACK_DEFINE 定义的栈，
 * thread_name 为诊断用的线程名，thread_prio 经 DS_PRIO_HIGH()/DS_PRIO_MID()/DS_PRIO_LOW() 书写。
 */
#define DS_THREAD_DEFINE(obj_name, stack_name, thread_name, entry_fn, arg_ptr,         \
                        thread_prio)                                                    \
    static struct ds_thread obj_name = {                                                \
        .stack = (stack_name),                                                         \
        .words = (uint32_t)(sizeof(stack_name) / sizeof((stack_name)[0])),             \
        .entry = (entry_fn),                                                           \
        .arg = (arg_ptr),                                                              \
        .prio = DS_OS_PRIO_MAP(thread_prio),                                           \
        .handle = NULL,                                                                \
        .name = (thread_name),                                                         \
    }

/* 静态定义信号量，随后经 ds_sem_init() 初始化 */
#define DS_SEM_DEFINE(name) static struct ds_sem name

/* 静态定义互斥锁，随后经 ds_mutex_init() 初始化 */
#define DS_MUTEX_DEFINE(name) static struct ds_mutex name

/* 静态定义消息队列，随后经 ds_msgq_init() 初始化并绑定缓冲区 */
#define DS_MSGQ_DEFINE(name) static struct ds_msgq name

/* 静态定义软定时器，随后经 ds_timer_init() 初始化 */
#define DS_TIMER_DEFINE(name) static struct ds_timer name

#endif /* DS_OS_KERNEL_H_ */
