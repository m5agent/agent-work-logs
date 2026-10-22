# 通用固件审查与模拟主机服务架构报告

## 背景

当前平台以 UIFlow2 验证为主，但用户希望后续也审查 M5Burner/WebBurner 类固件。
同时需要决定模拟主机服务以什么粒度提供给设备中心：每个设备一个还是多个实例，
是否预烧录 UIFlow2，以及是否维持类似构建容器的 ready 池。

## 结论

### 固件范围

模拟器不应被定义为 UIFlow2 专用。技术上可以运行其他固件，但必须满足兼容条件，
并且需要把“完整镜像”或“分段镜像 + 地址”作为正式输入，而不是只接受设备目录中
预置的 UIFlow2 下载项。

建议新增通用 firmware manifest，支持：

- `merged-flash`：完整 merged `.bin`；
- `segmented-flash`：bootloader、partition table、app、filesystem 和地址；
- 芯片、Flash 大小、SHA-256、来源、许可证；
- 可选 ELF、MAP、`flasher_args.json` 和 sdkconfig。

### 实例和预烧录

设备型号不应是单例。推荐“每型号模板 + 每 lease 独占实例”：

- 同类设备可以并行多个副本；
- 每个实例都有自己的虚拟 Flash、网络、串口和输入；
- 任务结束后销毁实例或恢复干净快照；
- 不通过 guest reset 在租户之间复用实例。

预烧录 UIFlow2 只适合演示和实时预览，因为快，但版本容易过期且状态可变。正式
测试和固件审查应从不可变基准 Flash 启动，烧录任务提供的精确 artifact。推荐：

```text
缓存后端镜像
  + 冷启动任务实例
  + exact firmware
  + copy-on-write flash
  + isolated network
  + evidence bundle
```

对 CoreS3、StickS3、Core2、Tab5 可选保留 `min_ready=1` 的演示/预览实例；其他型号
按需启动。不要默认把 14 个型号全部常驻启动。

### 与 build-esp-docker 的关系

本机 `build-esp-docker` 并不是 prestarted ready 容器池，而是：

```text
缓存官方 IDF image
  -> docker run --rm 一次性构建容器
  -> 项目锁 + 全局并发限制
  -> 产物 JSONL
```

模拟服务可复用其“镜像缓存、一次性 worker、并发槽、结构化结果”模式，但需要新增
设备 lease、虚拟 Flash overlay、串口/画面流、网络命名空间和容错清理。

### 实时渲染

实时渲染和 ready 池是两个正交问题：

- ready 池解决启动延迟和容量；
- 实时渲染解决人工预览和交互；
- 自动化测试优先使用截图、串口和状态轮询；
- 人工预览使用 WebSocket/WebRTC 帧流；
- 设备目录只缓存缩略图或最近一帧，并明确标记状态可能过期。

## 交付变更

- 项目名称和定位改为固件模拟与审查平台；
- 新增“固件支持与审查”说明；
- 新增 `docs/project-backlog.md`，把网络、通用固件入口和服务化列为待办；
- 新增 `docs/simulator-service-architecture.md`，记录实例、预烧录、渲染和池化方案；
- 更新设备中心契约和 Web 文案，不再把固件入口写成仅 UIFlow2。

源码提交：`835d0358bad098487cc5a77d4ee4165be14de40c`。

## 验证结果

| 检查 | 状态 | 依据 |
| --- | --- | --- |
| 平台 Python 测试 | PASS | 49/49 |
| runtime coverage | PASS | 校验通过 |
| peripheral catalog | PASS | 校验通过 |
| JavaScript syntax | PASS | 相关 Web 文件 `node --check` |
| 通用固件实体导入 | NOT RUN | 仅完成契约和 backlog |
| 网络端到端 | NOT RUN | 现有后端能力已确认，集成未执行 |
| worker pool / rendering | NOT RUN | 设计评审 |
| 全量设备矩阵 | NOT RUN | 本轮为文档和架构任务 |
| 真机 | NOT RUN | 无真机操作 |

## 验证边界

- 当前底层 `esp_flash.py` 可接收镜像路径，不等于 M5Burner/WebBurner 所有格式都能
  自动烧录；
- 某些站点提供 app-only 镜像，必须补齐 bootloader、分区表和地址，不能伪造为完整镜像；
- 任何未在相同 SoC/板级 profile/控制器路径上验证的固件，都不能用本平台结果直接
  对外宣称可用或安全；
- 模拟 PASS 仍不等于真机 PASS。

## 风险与回滚

- 风险：如果直接共享预烧录实例，任务间会残留 NVS、文件系统、网络和输入状态；
- 风险：直接把 review artifact 接入宿主网络会破坏隔离边界；
- 回滚：文档变更可撤销源码提交 `835d035`；本记录不改变当前矩阵执行逻辑。
