# 最小的cmake版本
cmake_minimum_required(VERSION 3.22.1)

#####################################################################
# os（内核 API 后端）: 跨芯片共享仓, 不含任何芯片相关的内容。
#
# 实现契约层定义的内核 API。后端按 OS 分目录（freertos/、zephyr/ ...）,
# 后端只调用对应 OS 的公开内核 API。具体这个 OS 内核由哪个芯片 SDK 组件
# 提供, 是芯片侧的事——os 仓只链接抽象目标 os_kernel（由 chip 仓定义),
# 不出现任何芯片 SDK 的组件名。
#
# 与 702 NSS32 一致: 模块是 OBJECT 库, 只链接下层的依赖。
#####################################################################

add_library(os OBJECT)
target_sources(os PRIVATE
    ${CMAKE_CURRENT_LIST_DIR}/freertos/ds_thread.c
    ${CMAKE_CURRENT_LIST_DIR}/freertos/ds_sem.c
    ${CMAKE_CURRENT_LIST_DIR}/freertos/ds_mutex.c
    ${CMAKE_CURRENT_LIST_DIR}/freertos/ds_msgq.c
    ${CMAKE_CURRENT_LIST_DIR}/freertos/ds_timer.c
    ${CMAKE_CURRENT_LIST_DIR}/freertos/ds_heap.c
    ${CMAKE_CURRENT_LIST_DIR}/freertos/ds_time.c
    ${CMAKE_CURRENT_LIST_DIR}/freertos/ds_irq.c
)
# 公开头目录（后端注入头 <ds/ds_os_kernel.h>）
target_include_directories(os PUBLIC
    ${CMAKE_CURRENT_LIST_DIR}/freertos/include
)
# 依赖: pubif 契约（下层模块）+ 所选 OS 的内核接口（抽象目标 os_kernel,
# 由 chip 仓定义为本芯片 SDK 里提供该 OS 内核的组件）。
target_link_libraries(os PUBLIC
    pubif
    os_kernel
)
