# StackChan 舞蹈 demo 卡顿定位

- 日期：`2026-10-31`
- 结果：`PARTIAL`（已定位主因，尚未改代码消除视觉跳变）
- 工作类型：`service_debug`
- 问题来源：用户反馈 StackChan 舞蹈 demo 已能动，但看起来卡，询问是电脑性能还是采样问题
- 固件：完整 Flash SHA-256 `c854d3ac6b958439ad30c5277266575d8765f228febf75de243da5d011904542`
- Browser runtime：WASM `5d6c36bdafc1129c2652b5ba9422f3deb5ab170475748cea96fdc4cf9520a993`，导出 manifest `c27de9d6cc7230829d368b82fbf23a9f0cc39146dc716cab1e1eefd05f17b985`
- 环境：macOS、Chrome 156、Metal/SwiftShader、本机 Device Service `/api/v1`

## 结论

卡顿主要不是电脑性能不足，而是**运动状态采样稀疏，且 3D 表现层对每个新状态做瞬时跳转**。

同一固件在原生 Device Service 中可正常烧录、启动并输出真实非空画面；在 browser-QEMU 中，
3D 关节只在 SCS QOM 快照变化时更新。多次运行都只得到约 23 个状态样本、30 个位置包；
状态间隔中位数约 `1.07–1.66 s`，而画面轮询通常为 `33–47 ms`。

关闭整帧抓取后，30 个位置包和约 1 秒级状态间隔没有改善；Metal 与 SwiftShader 也都能达到
相同的 30 个位置包。因此，整帧抓取和主机 GPU 不是本轮跳变的首要原因。电脑较慢会拉长首帧和
部分帧间隔，但不会把瞬时跳变变成连续动画。

## 关键证据

- Browser 硬件加速、保持整帧抓取：23 个状态样本，状态间隔中位数 `1.074 s`，位置包 `30`
- Browser 硬件加速、关闭整帧抓取：23 个状态样本，状态间隔中位数 `1.088 s`，位置包 `30`
- Browser SwiftShader、关闭整帧抓取：23 个状态样本，状态间隔中位数 `1.501 s`，位置包 `30`
- 原生 Device Service：真实虚拟烧录成功，串口出现 `SERVO ready` 和 `StackChan auto-dance started`，画面为真实 `320×240` 非空帧

## 文件

- `report.md`：完整测量、因果分析和修复建议
- `run.json`：结构化结果
- `evidence/sampling-metrics.md`：各采样模式的对比数据
- `evidence/native-service.md`：原生 Device Service 启动与画面证据

## 未覆盖项

- 尚未实现“保留原始 QOM 证据、只对 3D 表现做插值”的修复。
- 不声称真机 SCSCL 机械运动、速度控制或电气行为已通过。
- 保持整帧抓取的两个复跑均观察到引擎 Worker 清理失败；关闭整帧抓取时清理通过。该问题需独立修复。
