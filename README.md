# dream_seek_foundation_os

## 简介

DreamSeek 的 **DSKL 内核层 / os 部分**：实现 DSAL 契约（`ds/ds_kernel.h`）定义的内核 API，
让上层在 Zephyr、FreeRTOS、RT-Thread、Linux 等不同 OS 上使用同一套接口。

属于 DreamSeekTeam 嵌入式平台的 **DSKL 层**（平台层，由平台研发维护）。
当前已实现后端：**FreeRTOS**。

设计文档：`doc/architecture/design/dream-seek-dsal-dskl.md`。

## 在代码树中的位置

| 检出路径 | 说明 |
| --- | --- |
| `source/platform/dskl/os` | 与 `dsal/`（抽象层）、`dskl/chip/`（芯片适配）并列 |

由 registry 仓 [dream_seek_tool_repo](https://github.com/DreamSeekTeam/dream_seek_tool_repo) 的 manifest 检出，执行 `dreamseek init` 后出现在该位置。

## 目录结构

```text
os/
├── freertos/                      # FreeRTOS 后端（已实现）
│   ├── include/ds/ds_os_kernel.h  # 后端注入：句柄布局、静态定义宏、优先级映射
│   ├── ds_thread.c  ds_sem.c  ds_mutex.c  ds_msgq.c  ds_timer.c
│   ├── ds_heap.c  ds_time.c
├── generic/                       # 扩展对象的唯一实现（只依赖内核 API，各 OS 后端通用）
│   ├── ds_event.c  ds_condvar.c  ds_work.c  ds_fifo.c  ds_mem_slab.c
│   └── README.md                  # 对象一览与实现约定
├── tests/                         # 内核 API 一致性测试（待实现）
├── CMakeLists.txt                 # 组件注册
└── Kconfig                        # 线程登记表大小
```

## 跨芯片说明

本仓是跨芯片共享仓，只用 FreeRTOS 标准 API 与无前缀的标准内核头引用
（`#include "FreeRTOS.h"`）。**CPU/移植层相关的原语不在本仓实现**：
临界区（`ds_irq_lock/unlock`）、中断上下文判断（`ds_is_in_isr`）、CPU 循环计数
（`ds_cycle_get`）由 chip 仓提供（本仓需要时调用契约函数）。
所选 OS 内核由抽象目标 `os_kernel`（chip 仓定义）提供，本仓不出现任何芯片 SDK 组件名。

## FreeRTOS 后端要点

依赖规则：只依赖 DSAL 契约与 FreeRTOS 内核 API，不认识任何芯片。

- **静态创建**：对象一律经 `DS_*_DEFINE` 静态定义，以 `*Static` 接口创建；
  要求 SDK 开启静态分配与定时器服务（已写成编译期断言）。
- **节拍换算**：`ds_os_ticks()` 向上取整后再加一个节拍，保证休眠与等待不短于指定值
  （SDK 的 n 拍延迟实际只睡 n−1 到 n 拍）；`DS_NO_WAIT` 换算为 0，只探测不阻塞。
  系统节拍建议 1000Hz（工程 `prj.conf` 的 `CONFIG_FREERTOS_HZ`），误差在 1 毫秒内。
- **中断安全**：`ds_sem_give()` 与不等待的 `ds_msgq_put()` 可在中断里调用，走 FromISR 接口；
  `ds_is_in_isr()` 以“当前上下文能否让出”判定，关中断临界区内同样返回真。
- **优先级**：契约数值越小优先级越高，FreeRTOS 相反，由 `DS_OS_PRIO_MAP()` 反向映射。
- **线程反查**：FreeRTOS 的任务句柄无法反查契约的线程对象，用登记表记录启动过的线程，
  登记表大小由 Kconfig `DS_OS_THREAD_REGISTRY_SIZE` 给出；表满时 `ds_thread_start()` 返回 `-ENOMEM`。
- **软定时器**：本版内核没有切换单次与周期的公开接口，单次定时在回调返回后由跳板自停。
- **软定时器之外的限制**：FreeRTOS 没有运行期改线程名的接口，`ds_thread_name_set()` 返回 `-ENOTSUP`；
  `ds_irq_connect()` 暂不支持直接连接裸中断源。

## 扩展对象（generic）

`generic/` 下的扩展对象只实现一次：只调用内核 API Core 原语，不调用任何 OS 的专有接口，
各 OS 后端自动获得。每个对象由 `Kconfig` 开关控制（默认 `n`）：事件位（`DS_OS_EVENT`）、
条件变量（`DS_OS_CONDVAR`）、工作队列（`DS_OS_WORK`）、指针队列（`DS_OS_FIFO`）、
内存块池（`DS_OS_MEM_SLAB`）；契约头在 `dsal/include/ds/ds_<对象>.h`，开关关闭时包含即报错。
对象一览与实现约定见 [generic/README.md](generic/README.md)。

## 验证

`source/sample/platform/dskl/os/` 下的**原子样例**（一个内核原语一个样例）在正点原子
DNESP32S3 开发板（COM8）上逐项验证，2026-11-28 全部通过：

| 样例 | 被测对象 | 检查项 |
| --- | --- | --- |
| `os/thread` | 线程：静态定义、启动、反查、休眠 | 5 项 PASS |
| `os/sem` | 信号量：初始化、释放、获取、计数 | 9 项 PASS |
| `os/mutex` | 互斥锁：加锁、解锁、不可递归、持锁者约束 | 8 项 PASS |
| `os/msgq` | 消息队列：先进先出、队满队空、清空 | 9 项 PASS |
| `os/timer` | 软定时器：周期、单次、停止 | 8 项 PASS |
| `os/time` | 毫秒时钟、循环计数、休眠 | 4 项 PASS |
| `os/atomic` | 原子操作：单线程运算、多线程争用 | 4 项 PASS |
| `os/mem` | 堆：分配、清零分配、重分配、释放 | 5 项 PASS |
| `os/irq` | 临界区：进入、嵌套、退出、上下文判定 | 7 项 PASS |

扩展对象样例（2026-12-01，同板）：

| 样例 | 被测对象 | 检查项 |
| --- | --- | --- |
| `os/event` | 事件位：置位、清除、等待任意位与全部位、等待者槽位满 | 17 项 PASS |
| `os/condvar` | 条件变量：持锁等待、超时、signal 与 broadcast | 10 项 PASS |
| `os/work` | 工作队列：提交顺序、重复提交、处理函数内再次提交 | 10 项 PASS |
| `os/fifo` | 指针队列：先进先出、阻塞等待生产者 | 11 项 PASS |
| `os/mem_slab` | 内存块池：分配、归还、越界与重复释放校验、等待 | 20 项 PASS |

过程中修复的问题记录在对应样例的 README「验证记录」里（节拍换算、`DS_NO_WAIT` 语义、
fifo 样例的计时起点）。
与 OS 无关的一致性测试（`os/tests`）随后续批次提供。

## 状态

已实现：FreeRTOS 后端的全部内核 API 原语；`generic` 扩展对象（事件、条件变量、工作队列、指针队列、内存块池）。
待后续批次：`generic` 任务监控等对象、`tests` 一致性测试、`zephyr`/`rtthread`/`linux` 后端。
