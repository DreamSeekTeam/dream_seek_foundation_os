# os/generic：扩展对象唯一实现

按 adapter 设计 2.4/4.2 节，`ds_event`（事件位）、`ds_condvar`、
`ds_work`/`ds_work_queue`（分级工作队列）、`ds_fifo`、`ds_mem_slab`、
任务监控等 **Extended 扩展对象** 只在这里实现一次（仅依赖内核 API
Core 原语），各 OS 后端自动获得。

> **P2 最小闭环批次未实现**，随平台各层消费需求落地（下一批）。
