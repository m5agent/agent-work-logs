# ESP 虚拟设备热门固件烧录验证报告

## 背景

- 来源：用户要求下载当前公开 M5Burner 热门固件，通过虚拟设备验证可烧录性。
- 现象或需求：不仅判断镜像能否写入，还要确认 QEMU 会话能否启动；无法获得完整应用证据时，保留 QOM/寄存器状态。
- 目标：验证跨多个设备族的热门镜像烧录路径，并区分 `flash`、`boot`、`visual_or_physical` 三层结果。

## 结论

- 状态：`PARTIAL`
- 关键判断：7 个抽样镜像均可通过 Device Service 上传、组合为设备 Flash 尺寸镜像，并成功写入独立的 QEMU 虚拟 Flash。
- 启动结果不一致：2 个镜像有可确认首帧，3 个 S3 镜像在启动阶段断言或重启，2 个 C6 UIFlow2 镜像只观察到 bootloader 级串口，未取得应用级画面。
- 改动范围：只执行验证和证据采集，未改动源码，也未执行会话清理。

## 样本

| 设备 | 固件 | 版本 | 原始大小 |
| --- | --- | --- | ---: |
| StickS3 | Bruce 1.15-m5stack-sticks3 | 1.15 | 4,207,120 B |
| CoreS3 | CoreS3 UserDemo | v0.15 | 7,154,688 B |
| StopWatch | StopWatch User Demo | v0.5 | 3,854,192 B |
| Cardputer ADV | AdvanceOS For Cardputer ADV | 1.5.4 | 4,194,304 B |
| Cardputer ADV | WiFi CSI Radar ADV + m5 launcher | 2.0 | 4,194,304 B |
| Nesso N1 | UIFlow2.0 Nesso N1 | v2.5.3 | 16,773,120 B |
| NanoC6 | UIFlow2.0 NanoC6 | v2.5.3 | 4,186,112 B |

## 证据

### 执行

- 所有固件通过公开 M5Burner API 获取当前版本元数据和公开 CDN 镜像。
- 所有运行通过本机 Device Service `/api/v1` 的 artifacts、firmware、sessions、qom-snapshot、evidence 和 stop 接口完成。
- 没有直接启动 QEMU runner，没有删除或 purge 会话。
- 每份证据包包含会话清单、串口、日志、可用帧与 QOM 快照。

### 逐固件结果

| 设备 / 固件 | 静态分析 | 烧录验证 | 应用/画面观察 | 结论 |
| --- | --- | --- | --- | --- |
| StickS3 / Bruce 1.15 | 通过 | 通过 | 串口出现启动断言并反复重启，帧为黑屏 | `PARTIAL` |
| CoreS3 / User Demo v0.15 | 通过 | 通过 | 有效首帧；同时出现 I2C ACK 错误和 BMM150 未检测 | `PARTIAL` |
| StopWatch / User Demo v0.5 | 分析器误报备用 OTA 分区 | 通过 | 应用进入 Launcher，有效首帧 | `PASS`（视觉）；静态分析器需修 |
| Cardputer ADV / AdvanceOS 1.5.4 | 分析器误报备用 OTA 分区 | 通过 | 启动断言并重启，帧为黑屏 | `PARTIAL` |
| Cardputer ADV / WiFi CSI Radar 2.0 | 通过 | 通过 | 启动断言并重启，帧为黑屏 | `PARTIAL` |
| Nesso N1 / UIFlow2 v2.5.3 | 通过 | 通过 | 仅观察到 bootloader 串口及 I2C 初始化错误，帧为黑屏 | `PARTIAL` |
| NanoC6 / UIFlow2 v2.5.3 | 通过 | 通过 | 无显示设备；仅观察到 bootloader 串口 | `PARTIAL` |

### 状态快照

- 每个设备均生成 `/machine` QOM 快照。
- StickS3 标准化状态成功返回：电池约 4000 mV、输入 5000 mV、充电状态 false、BMI270 加速度 `(0, 0, 1)`、角速度 `(0, 0, 0)`。
- 其他设备当前返回 `device_state_not_modelled`，因此 QOM 快照是本次的主要寄存器/对象层证据。

## 发现的问题

1. **固件静态分析存在误报**：包含双 OTA 分区的镜像在备用槽为 `0xff` 时被整体标记为无效，尽管主 OTA 应用镜像、分区表和启动日志均有效。该规则应区分“已存在的有效应用”和“合法的空备用槽”。
2. **若干热点固件在 QEMU 中启动断言**：当前缺少对应 ELF 符号化，尚不能判断是 QEMU 板级模型、固件硬件假设还是启动配置差异。
3. **C6 UIFlow2 应用启动证据不足**：Nesso N1 与 NanoC6 仅看到 bootloader 输出，需要增加串口等待窗口和 UIFlow 特定就绪标记。
4. **设备状态覆盖不均**：只有 StickS3 有标准化 device-state；其他设备仍依赖 QOM 快照。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | `NOT RUN` | 使用公开已发布镜像，未重新构建 |
| flash | `PASS` | 7/7 会话 `flash.verified=true`，独立虚拟 Flash |
| transport | `PARTIAL` | 各会话均有串口或 QOM 响应，但应用级就绪程度不同 |
| device_response | `PARTIAL` | CoreS3、StopWatch 有有效帧；其他样本未取得完整设备响应 |
| data_behavior | `PARTIAL` | StickS3 M5PM1/BMI270 状态可读，其他设备尚无标准化状态 |
| visual_or_physical | `PARTIAL` | 2 个有效首帧；多个固件黑屏或启动异常 |

## 验证边界

本记录只证明抽样固件在当前 QEMU/Device Service 环境中的烧录和启动表现，不是真机兼容性结论，也不证明固件本身稳定或不稳定。没有验证射频、云端账号、SD 卡内容、长期运行和完整外设组合。

## 风险与回滚

所有操作使用按会话隔离的虚拟 Flash，没有写真实设备；会话已停止但保留历史，可按 session ID 重新读取。回滚不需要恢复真实设备状态。
