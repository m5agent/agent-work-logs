# 通用固件审查与模拟主机服务架构

- 日期：`2026-10-22`
- 结果：`REVIEW`
- 工作类型：`report`
- 问题来源：确认项目是否只支持 UIFlow2，以及模拟主机服务应采用何种实例和预烧录策略
- 源码版本：`m5agent/m5stack-esp-emulator @ 835d0358bad098487cc5a77d4ee4165be14de40c`
- 环境：macOS Apple Silicon；设计/文档评审；未启动设备矩阵

## 结论

项目定位调整为 M5Stack 全量 Flash 固件模拟与审查平台。UIFlow2 是当前验证
最完整的固件族，但不是架构上的唯一目标。

其他 ESP-IDF、Arduino、MicroPython 和自研固件是否可运行，取决于：

- SoC 与板级 profile 匹配；
- 完整 merged flash，或带准确偏移的 bootloader/partition/app/filesystem 分段；
- Flash、PSRAM、eFuse、分区和安全启动模式兼容；
- 所需控制器、总线和外设模型已覆盖。

当前底层烧录工具已接受任意镜像路径，但固件清单、通用 manifest、静态镜像检查、
分段烧录和审查证据仍是 P0 待办，不能宣称任意 M5Burner/WebBurner 固件已经开箱可审。

服务化推荐：

- 设备型号是模板，不是单例；
- 每个 lease 独占一个模拟实例；
- 同一型号可创建多个副本，但不能共享可变 Flash、串口、输入或网络；
- 默认冷启动任务实例，所有后端镜像缓存；
- 只为 CoreS3、StickS3、Core2、Tab5 等热门预览型号保留少量 warm/demo 实例；
- 固件审查必须使用 exact artifact、隔离网络和一次性 overlay；
- UIFlow2 可以预烧录用于 UI 演示和实时预览，但不能作为审查任务的共享起始状态。

## 关键方案比较

| 方案 | 优点 | 缺点 |
| --- | --- | --- |
| 每型号一个长期实例、串行复用 | 成本低、简单 | 状态泄漏、排队、不适合恶意固件 |
| 每型号固定 N 个常驻实例 | 启动快、容量稳定 | 空闲资源贵、固件容易过期 |
| 每个 lease 冷启动 | 干净、可复现、隔离好 | 启动和烧录延迟较高 |
| 多租户共享实例 | 密度最高 | 状态、网络、输入和证据无法隔离，拒绝 |
| 混合 warm/cold 池 | 热型号低延迟，其余按需扩展 | 调度和可观测性更复杂，推荐 |

`build-esp-docker` 的实际设计是“缓存 IDF 镜像 + 一次性 `docker run --rm` +
项目锁/并发槽”，不是已启动的 ready 容器池。模拟服务可以复用这种镜像缓存和
一次性 worker 模式，再按需增加一个小的 warm pool。

## 关键证据

- `evidence/decision-summary.json`：架构决策摘要
- `evidence/platform-tests.txt`：平台测试 49/49 PASS
- `evidence/verification-summary.txt`：验证与 NOT RUN 边界

## 未覆盖项

- 通用 firmware manifest、分段镜像导入和静态审查：`NOT RUN`
- 网络通道端到端：`NOT RUN`
- 模拟服务 API、worker 池和渲染通道：`NOT RUN`
- 最新全量设备矩阵：`NOT RUN`
- 真机验证：`NOT RUN`
