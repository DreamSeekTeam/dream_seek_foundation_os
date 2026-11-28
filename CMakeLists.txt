# 最小的cmake版本
cmake_minimum_required(VERSION 3.22.1)

#####################################################################
# dream_seek_foundation_os（os）：内核 API 后端（FreeRTOS/ESP-IDF）
# 依赖规则（adapter 设计 4.2 节）：只依赖 pubif 契约与所选 OS 内核 API，
# 不认识任何芯片。组件名 os（目录名）。
# 另: freertos/include 提供 <ds/kernel_os.h>（经 ds/kernel.h 末尾引入）。
#####################################################################
idf_component_register(
    SRCS "freertos/ds_thread.c"
         "freertos/ds_sem.c"
         "freertos/ds_mutex.c"
         "freertos/ds_msgq.c"
         "freertos/ds_timer.c"
         "freertos/ds_heap.c"
         "freertos/ds_time.c"
         "freertos/ds_irq.c"
    INCLUDE_DIRS "freertos/include"
    REQUIRES pubif freertos heap esp_timer
)
