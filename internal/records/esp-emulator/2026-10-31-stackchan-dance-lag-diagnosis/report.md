# StackChan 舞蹈 demo 卡顿定位报告

## 背景

用户确认 StackChan 舞蹈 demo 已经能驱动虚拟关节，但画面中的机器人运动不连续，希望区分：

1. 本机电脑性能不足；
2. runtime 对舵机状态的采样或消费方式有问题。

本轮使用同一完整固件，分别走原生 Device Service 和项目定义的有界 browser-WASM harness。
两者证据分开记录，不能互相授予硬件或真机结论。

## 观测

### 原生 Device Service

- 通过 `/api/v1/artifacts`、`/api/v1/firmware/import` 和 `/api/v1/sessions` 完成真实虚拟烧录。
- 串口包含 `SERVO ready zeroX=460 zeroY=620 torque=1`、`StackChan auto-dance started` 和连续 cue。
- `/frame.png` 返回真实 `320×240` 非空舞蹈画面。
- 会话以 `purge=0` 停止，历史与 evidence ZIP 保留。

### Browser-WASM 采样

使用固定导出包 `public-site-stackchan-cardputer-final`：

| 模式 | 状态样本 | 状态间隔中位数 | 帧间隔中位数 | 位置包 |
| --- | ---: | ---: | ---: | ---: |
| Metal + 整帧抓取 | 23 | 1.074 s | 47.36 ms | 30 |
| Metal + 关闭整帧抓取 | 23 | 1.088 s | N/A | 30 |
| SwiftShader + 关闭整帧抓取 | 23 | 1.501 s | N/A | 30 |
| 历史 Metal 基线 | 23 | 1.659 s | 33.50 ms | 30 |

状态样本与位置包在三种模式中几乎不变。关闭整帧抓取和切换 GPU 后端不会增加舵机状态数量。
Metal 相比 SwiftShader缩短了部分间隔，说明主机图形性能是次要因素，但不是离散跳变的主因。

## 根因判断

### 数据面

固件主循环意图每 `50 ms` guest 时间写一次平滑插值位置，但 browser-QEMU 运行中最终只观察到
30 个位置包。3D 模型只在收到的 QOM 快照变化时更新，因此每个新位置都是一次可见跳变。

### 表现面

`qemuServoVisualCommands()` 将 present position 映射为 `durationMs: 0` 的 joint command。
这把“当前观测位置”准确地立即应用，但没有在两个稀疏快照之间提供视觉插值，所以用户看到的是
阶梯式运动。

### 整帧抓取与电脑性能

关闭整帧抓取后，状态数量和位置包数量没有变化；因此当前问题不能只归因于整帧抓取。
SwiftShader 比 Metal 的状态间隔更差，说明慢机器会让观感更糟，但即使硬件加速仍会跳。

## 建议修复方向

1. 保留原始 QOM、DOM 标签和证据中的 present position，不改变事实数据。
2. 在 3D 表现层按相邻样本时间差插值；明确标注这是一层展示平滑，不代表新增的 guest 采样。
3. 将舵机 QOM 读取与整帧抓取解耦，避免帧请求阻塞状态消息，虽然它不是本轮唯一根因。
4. 单独修复保持整帧抓取时偶发的 engine Worker 清理失败；关闭整帧抓取的复跑已经两次通过清理。

## 验证边界

- 本轮是虚拟设备与 browser-WASM 验证，不是物理舵机运动、速度曲线、扭矩、电气或机械测量。
- 本轮没有修改用户固件，也没有伪造 SCS 状态。
- 修复视觉平滑前，不能把当前 demo 描述为实时、连续的物理运动。
