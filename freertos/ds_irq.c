/**
 * @file ds_irq.c
 * @brief 中断与临界区内核 API 的 FreeRTOS 实现
 * @author wangyan (wangyan@lockin.com)
 * @date 2026-11-28
 *
 * @copyright Copyright (C) 2026 DreamSeek All Rights Reserved.
 *
 * @details
 *     临界区基于 SDK 的任务临界区接口实现：关中断并阻止调度，支持同一任务嵌套。
 *     平台内所有临界区共用同一把自旋锁，ds_irq_lock() 返回的键即指向该锁。
 *     外设中断由各驱动类的中断接口接管（如 GPIO 的引脚中断），
 *     直接连接裸中断源的场景本后端暂不支持。
 */
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

#include <ds/ds_kernel.h>

/* 全平台共用的临界区自旋锁 */
static portMUX_TYPE s_critical_mux = portMUX_INITIALIZER_UNLOCKED;

/**
 * @brief 进入临界区
 * @details
 *     关闭中断与调度，返回的键须原样传给 ds_irq_unlock()；支持嵌套。
 *     临界区内不得调用会阻塞或取锁的函数。
 * @return [ds_irq_key_t] 临界区键
 */
ds_irq_key_t ds_irq_lock(void)
{
    taskENTER_CRITICAL(&s_critical_mux);
    return (ds_irq_key_t)&s_critical_mux;
}

/**
 * @brief 退出临界区
 * @details
 *     恢复 ds_irq_lock() 之前的中断状态。
 * @param [in] key ds_irq_lock() 返回的键
 * @return [void] 无返回值
 */
void ds_irq_unlock(ds_irq_key_t key)
{
    taskEXIT_CRITICAL((portMUX_TYPE *)key);
}

/**
 * @brief 连接外部中断
 * @details
 *     本后端暂不支持直接连接裸中断源。
 * @param [in] irqn 中断号
 * @param [in] prio 中断优先级
 * @param [in] handler 中断服务函数
 * @param [in] param 服务函数参数
 * @return [int] 连接结果
 *  @retval [-ENOTSUP] 后端不支持直接连接中断
 */
int ds_irq_connect(int irqn, int prio, ds_thread_entry_t handler, void *param)
{
    (void)irqn;
    (void)prio;
    (void)handler;
    (void)param;
    return -ENOTSUP;
}

/**
 * @brief 判断当前是否处于中断上下文
 * @details
 *     以“当前上下文能否让出”判定：处于中断处理函数或关中断临界区内时返回真。
 *     SDK 的 xPortInIsrContext() 只认中断栈上的执行，在任务的临界区内返回假，故不使用。
 * @return [bool] true 表示处于中断上下文或关中断临界区
 */
bool ds_is_in_isr(void)
{
    return xPortCanYield() == pdFALSE;
}
