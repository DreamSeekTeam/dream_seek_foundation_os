# 最小的cmake版本
cmake_minimum_required(VERSION 3.22.1)

#####################################################################
# os（DSKL 的 OS 后端, 内核 API 的实现）: 跨芯片共享仓, 不含任何芯片相关的内容。
#
# 实现契约层定义的内核 API。后端按 OS 分目录（freertos/、zephyr/ ...）,
# 后端只调用对应 OS 的公开内核 API。具体这个 OS 内核由哪个芯片 SDK 组件
# 提供, 是芯片侧的事——os 仓只链接契约（dsal_contract）与抽象目标 os_kernel（由 chip 仓定义),
# 不出现任何芯片 SDK 的组件名。
#
# 模块是 OBJECT 库, 只链接下层的依赖。
#####################################################################

add_library(dskl_os OBJECT)
target_sources(dskl_os PRIVATE
    ${CMAKE_CURRENT_LIST_DIR}/freertos/ds_thread.c
    ${CMAKE_CURRENT_LIST_DIR}/freertos/ds_sem.c
    ${CMAKE_CURRENT_LIST_DIR}/freertos/ds_mutex.c
    ${CMAKE_CURRENT_LIST_DIR}/freertos/ds_msgq.c
    ${CMAKE_CURRENT_LIST_DIR}/freertos/ds_timer.c
    ${CMAKE_CURRENT_LIST_DIR}/freertos/ds_heap.c
    ${CMAKE_CURRENT_LIST_DIR}/freertos/ds_time.c
)
# 扩展对象按 Kconfig 开关参与编译（generic/：与 OS 无关的唯一实现，只调用内核 API）
if(CONFIG_DS_OS_EVENT)
    target_sources(dskl_os PRIVATE
        ${CMAKE_CURRENT_LIST_DIR}/generic/ds_event.c
    )
endif()

if(CONFIG_DS_OS_CONDVAR)
    target_sources(dskl_os PRIVATE
        ${CMAKE_CURRENT_LIST_DIR}/generic/ds_condvar.c
    )
endif()

if(CONFIG_DS_OS_WORK)
    target_sources(dskl_os PRIVATE
        ${CMAKE_CURRENT_LIST_DIR}/generic/ds_work.c
    )
endif()

if(CONFIG_DS_OS_FIFO)
    target_sources(dskl_os PRIVATE
        ${CMAKE_CURRENT_LIST_DIR}/generic/ds_fifo.c
    )
endif()

if(CONFIG_DS_OS_MEM_SLAB)
    target_sources(dskl_os PRIVATE
        ${CMAKE_CURRENT_LIST_DIR}/generic/ds_mem_slab.c
    )
endif()
# 公开头目录（后端注入头 <ds/ds_os_kernel.h>）
target_include_directories(dskl_os PUBLIC
    ${CMAKE_CURRENT_LIST_DIR}/freertos/include
)
# 依赖: DSAL 契约（下层）+ 所选 OS 的内核接口（抽象目标 os_kernel,
# 由 chip 仓定义为本芯片 SDK 里提供该 OS 内核的组件）。
target_link_libraries(dskl_os PUBLIC
    dsal_contract
    os_kernel
)
