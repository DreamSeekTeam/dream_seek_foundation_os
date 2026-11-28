# 最小的cmake版本
cmake_minimum_required(VERSION 3.22.1)

#####################################################################
# dream_seek_foundation_os（os）：内核 API 后端（FreeRTOS）
# 依赖规则（adapter 设计 4.2 节）：只依赖 pubif 契约与所选 OS 的内核 API，
# 不认识任何芯片。组件名 os（目录名）。
# freertos/include 提供 <ds/ds_os_kernel.h>（经 <ds/ds_kernel.h> 末尾引入）。
# 当前仅提供 FreeRTOS 后端；接入其它 OS 时按后端各自注册组件目录。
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
    REQUIRES pubif freertos heap esp_timer esp_hw_support
)
