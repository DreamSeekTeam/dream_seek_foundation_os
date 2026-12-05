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

/* FreeRTOS 内核头用**无前缀的标准形式**（FreeRTOS 官方布局）:
 * 标准 FreeRTOS 的头文件直接在移植的 include 目录下, 本就如此引用;
 * ESP-IDF 把内核头放在 .../include/freertos/ 子目录（命名空间隔离）,
 * 由芯片侧（chip 仓的 os_kernel 目标）把该子目录加入 include 路径,
 * 使无前缀形式同样可用。这样本头在两种布局下都能编译, 与芯片无关。 */
#include "FreeRTOS.h"
#include "queue.h"
#include "semphr.h"
#include "task.h"
#include "timers.h"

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
    int cpu; /* 绑定的核号；-1 表示不绑核（由调度器决定） */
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
 * @brief 毫秒向上取整为节拍
 * @details
 *     不足一个节拍的时长取一个节拍；用 64 位运算，长时间（数小时）不溢出。
 * @param [in] ms 毫秒数，不为 DS_NO_WAIT
 * @return [TickType_t] 节拍数
 */
static inline TickType_t ds_os_ticks_ceil(uint32_t ms)
{
    uint64_t ticks = ((uint64_t)ms * (uint64_t)configTICK_RATE_HZ + 999U) / 1000U;

    return (ticks >= (uint64_t)portMAX_DELAY) ? (TickType_t)(portMAX_DELAY - 1)
                                              : (TickType_t)ticks;
}

/**
 * @brief 延迟与超时用的节拍数
 * @details
 *     保证“不短于指定时长”：SDK 的 n 个节拍延迟实际只睡 n-1 到 n 个节拍
 *     （调用点可能紧邻一个节拍边界），所以向上取整后再加一个节拍，实际时长落在
 *     [ms, ms + 一个节拍] 内，超时不会提前到期。
 *     永久等待换算为 portMAX_DELAY；不等待（DS_NO_WAIT）为 0，只探测不阻塞。
 * @param [in] ms 毫秒数
 * @return [TickType_t] 节拍数
 */
static inline TickType_t ds_os_ticks(ds_timeout_t ms)
{
    if (ms == DS_WAIT_FOREVER) {
        return portMAX_DELAY;
    }
    if (ms == DS_NO_WAIT) {
        return 0;
    }
    if (ds_os_ticks_ceil(ms) >= (TickType_t)(portMAX_DELAY - 1)) {
        return (TickType_t)(portMAX_DELAY - 1);
    }
    return (TickType_t)(ds_os_ticks_ceil(ms) + 1U);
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
        .cpu = -1,                                                                     \
    }

/* 静态定义线程并绑定到指定核（cpu 为核号，0 起；越界时后端按 -EINVAL 拒绝启动） */
#define DS_THREAD_DEFINE_ON(obj_name, stack_name, thread_name, entry_fn, arg_ptr,      \
                            thread_prio, cpu_id)                                       \
    static struct ds_thread obj_name = {                                               \
        .stack = (stack_name),                                                         \
        .words = (uint32_t)(sizeof(stack_name) / sizeof((stack_name)[0])),             \
        .entry = (entry_fn),                                                           \
        .arg = (arg_ptr),                                                              \
        .prio = DS_OS_PRIO_MAP(thread_prio),                                           \
        .handle = NULL,                                                                \
        .name = (thread_name),                                                         \
        .cpu = (cpu_id),                                                               \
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
