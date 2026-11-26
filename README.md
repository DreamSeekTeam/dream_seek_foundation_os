# dream_seek_foundation_os

## 简介

DreamSeek OS 适配层：实现平台抽象层（`dream_seek_foundation_adapter`）定义的内核 API 契约，提供各 OS 的统一适配。

属于 DreamSeekTeam 嵌入式平台的 **foundation（os）层**（平台层，由平台研发维护）。

## 目录结构

```text
os/
├── freertos/       # FreeRTOS 适配（NSS32、BL616、GR5525、ESP32）
├── zephyr/         # Zephyr 适配（nRF52840、nRF54L20 等）
├── rtthread/       # RT-Thread 适配
├── linux/          # Linux 适配（T41、T32，同时是宿主机测试后端）
├── generic/        # 扩展对象的唯一实现（事件、条件变量、工作队列等）
└── tests/          # osif 一致性测试
```

## 在代码树中的位置

| 检出路径 | 说明 |
| --- | --- |
| `source/platform/adapter/os` | 与 `pubif/`（契约层）、`chip/`（芯片适配层）并列 |

由 registry 仓 [dream_seek_tool_repo](https://github.com/DreamSeekTeam/dream_seek_tool_repo) 的 manifest 检出，执行 `dreamseek init` 后出现在该位置。

## 状态

> 本仓库目前为骨架，内容待填充。
