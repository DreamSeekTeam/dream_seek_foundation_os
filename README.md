# dream_seek_foundation_os

## 简介

DreamSeek OS 适配层：实现契约层（`dream_seek_foundation_adapter`，`ds/ds_kernel.h`）定义的内核 API，
让上层在 Zephyr、FreeRTOS、RT-Thread、Linux 等不同 OS 上使用同一套接口。

属于 DreamSeekTeam 嵌入式平台的 **foundation（os）层**（平台层，由平台研发维护）。
当前已实现后端：**FreeRTOS**。

## 在代码树中的位置

| 检出路径 | 说明 |
| --- | --- |
| `source/platform/adapter/os` | 与 `pubif/`（契约层）、`chip/`（芯片适配层）并列 |

由 registry 仓 [dream_seek_tool_repo](https://github.com/DreamSeekTeam/dream_seek_tool_repo) 的 manifest 检出，执行 `dreamseek init` 后出现在该位置。

## 目录结构

```text
os/
├── freertos/                      # FreeRTOS 后端（已实现）
│   ├── include/ds/ds_os_kernel.h  # 后端注入：句柄布局、静态定义宏、优先级映射
│   ├── ds_thread.c  ds_sem.c  ds_mutex.c  ds_msgq.c  ds_timer.c
│   ├── ds_heap.c  ds_time.c  ds_irq.c
├── generic/                       # 扩展对象的唯一实现（事件、条件变量、工作队列等，待实现）
├── tests/                         # 内核 API 一致性测试（待实现）
├── CMakeLists.txt                 # 组件注册
└── Kconfig                        # 线程登记表大小
```

## FreeRTOS 后端要点

依赖规则：只依赖 pubif 契约与 FreeRTOS 内核 API，不认识任何芯片。

- **静态创建**：对象一律经 `DS_*_DEFINE` 静态定义，以 `*Static` 接口创建；
  要求 SDK 开启静态分配与定时器服务（已写成编译期断言）。
- **中断安全**：`ds_sem_give()` 与不等待的 `ds_msgq_put()` 可在中断里调用，走 FromISR 接口；
  `ds_is_in_isr()` 以“当前上下文能否让出”判定，关中断临界区内同样返回真。
- **优先级**：契约数值越小优先级越高，FreeRTOS 相反，由 `DS_OS_PRIO_MAP()` 反向映射。
- **线程反查**：FreeRTOS 的任务句柄无法反查契约的线程对象，用登记表记录启动过的线程，
  登记表大小由 Kconfig `DS_OS_THREAD_REGISTRY_SIZE` 给出；表满时 `ds_thread_start()` 返回 `-ENOMEM`。
- **软定时器**：本版内核没有切换单次与周期的公开接口，单次定时在回调返回后由跳板自停。
- **软定时器之外的限制**：FreeRTOS 没有运行期改线程名的接口，`ds_thread_name_set()` 返回 `-ENOTSUP`；
  `ds_irq_connect()` 暂不支持直接连接裸中断源。

## 验证

`source/sample/platform/adapter/osif`（内核 API 冒烟测试样例）在正点原子 DNESP32S3 开发板上
逐项检查时间、信号量、互斥锁、消息队列、软定时器、线程、原子操作与临界区、堆，当前全部通过。
与 OS 无关的一致性测试（`os/tests`）随后续批次提供。

## 状态

已实现：FreeRTOS 后端的全部内核 API 原语。
待后续批次：`generic` 扩展对象、`tests` 一致性测试、`zephyr`/`rtthread`/`linux` 后端。
