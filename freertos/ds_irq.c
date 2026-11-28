/**
 * @file ds_irq.c
 * @brief 中断与临界区 Core 原语（FreeRTOS/ESP-IDF 后端）
 * @author wangyan (18501916597@163.com)
 * @date 2026-11-28
 *
 * @copyright Copyright (C) 2026 DreamSeek All Rights Reserved.
 */
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <esp_cpu.h>

#include <ds/kernel.h>
#include <ds/errno.h>

static portMUX_TYPE s_critical_mux = portMUX_INITIALIZER_UNLOCKED;

ds_irq_key_t ds_irq_lock(void)
{
    taskENTER_CRITICAL(&s_critical_mux);
    /* 键由 mux 自身承载（单 mux 策略），返回占位值供成对解锁 */
    return (ds_irq_key_t)&s_critical_mux;
}

void ds_irq_unlock(ds_irq_key_t key)
{
    taskEXIT_CRITICAL((portMUX_TYPE *)key);
}

bool ds_is_in_isr(void)
{
    return xPortInIsrContext();
}

int ds_irq_connect(int irqn, int prio, ds_thread_entry_t handler, void *param)
{
    /* 通用中断连接：驱动类（GPIO/UART）各自使用其外设驱动的中断
     * 机制（如 gpio_isr_handler_add），本接口为裸中断预留；
     * 首批平台无裸中断需求，返回不支持 */
    (void)irqn;
    (void)prio;
    (void)handler;
    (void)param;
    return -ENOTSUP;
}
