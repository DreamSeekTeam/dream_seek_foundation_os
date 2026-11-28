/**
 * @file kernel_os.h
 * @brief 内核 API 后端注入（FreeRTOS/ESP-IDF）：句柄布局与静态定义宏
 * @author wangyan (18501916597@163.com)
 * @date 2026-11-28
 *
 * @copyright Copyright (C) 2026 DreamSeek All Rights Reserved.
 *
 * 经 ds/kernel.h 末尾引入（OS 编译期唯一确定；模块只包含 ds/kernel.h，
 * 不直接包含本头）。静态创建走 FreeRTOS 的 *Static 接口，故要求
 * configSUPPORT_STATIC_ALLOCATION=1（下方编译期断言固化该硬性要求）。
 */
#ifndef DS_KERNEL_OS_H_
#define DS_KERNEL_OS_H_

#include <stdint.h>
#include <stddef.h>

#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <freertos/semphr.h>
#include <freertos/queue.h>
#include <freertos/timers.h>

#ifdef __cplusplus
extern "C" {
#endif

/* 回调类型（与 ds/kernel.h 的 ds_timer_cb_t 同一签名，C23 下可独立声明） */
typedef void (*ds_timer_cb_t)(void *arg);

/* SDK 硬性要求固化为编译期断言（adapter 设计 4.1 节） */
_Static_assert(configSUPPORT_STATIC_ALLOCATION == 1,
               "DreamSeek 内核 API 静态创建要求 configSUPPORT_STATIC_ALLOCATION=1");

/* 优先级映射：契约数值越小越高，与 FreeRTOS 一致；0 为 idle 保留，
 * 后端把 <1 的优先级钳到 1 */
#define DS_OS_PRIO_MIN 1

/** 线程句柄（静态创建：TCB + 栈引用 + 启动参数） */
struct ds_thread {
    StaticTask_t tcb;
    StackType_t *stack;
    uint32_t words;
    TaskFunction_t entry;
    void *arg;
    UBaseType_t prio;
    TaskHandle_t handle;
    const char *name;
};

/** 信号量句柄（计数/二值） */
struct ds_sem {
    StaticSemaphore_t impl;
};

/** 互斥锁句柄 */
struct ds_mutex {
    StaticSemaphore_t impl;
};

/** 消息队列句柄（buf 由使用方提供：count*size 字节） */
struct ds_msgq {
    StaticQueue_t impl;
};

/** 软定时器句柄（cb/arg 供三段跳板转发，FreeRTOS 回调签名不同） */
struct ds_timer {
    StaticTimer_t impl;
    ds_timer_cb_t cb;
    void *arg;
};

/** 栈定义：按字节声明，内部按 StackType_t 对齐与取整 */
#define DS_THREAD_STACK_DEFINE(name, bytes)                                    \
    static StackType_t name[((bytes) + sizeof(StackType_t) - 1) /              \
                            sizeof(StackType_t)]

/** 线程静态定义（随后经 ds_thread_start 启动） */
#define DS_THREAD_DEFINE(name, stack_name, entry_fn, arg_ptr, prio_v)          \
    static struct ds_thread name = {                                           \
        .stack = (stack_name),                                                 \
        .words = (uint32_t)(sizeof(stack_name) / sizeof(StackType_t)),         \
        .entry = (entry_fn),                                                   \
        .arg = (arg_ptr),                                                      \
        .prio = (UBaseType_t)((prio_v) < DS_OS_PRIO_MIN ? DS_OS_PRIO_MIN       \
                                                        : (prio_v)),           \
        .handle = NULL,                                                        \
        .name = #name,                                                         \
    }

/** 信号量静态定义 */
#define DS_SEM_DEFINE(name) static struct ds_sem name

/** 互斥锁静态定义 */
#define DS_MUTEX_DEFINE(name) static struct ds_mutex name

/** 消息队列静态定义（缓冲另行定义并传入 ds_msgq_init） */
#define DS_MSGQ_DEFINE(name) static struct ds_msgq name

/** 软定时器静态定义 */
#define DS_TIMER_DEFINE(name) static struct ds_timer name

#ifdef __cplusplus
}
#endif

#endif /* DS_KERNEL_OS_H_ */
