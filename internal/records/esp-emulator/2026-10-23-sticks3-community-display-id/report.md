# StickS3 社区固件显示链路与面板识别报告

## 背景

- 来源：用户测试 CYBER CLOCK v1.1.2 时发现界面只剩一个角。
- 固件：社区 CYBER CLOCK `v1.1.2`，上游提交
  `4ba5788696a5a3b265104c939760951cb4f53a63`。
- 目标：判断问题属于固件绘图、显示旋转还是模拟面板模型，并恢复模拟器显示。

## 结论

- 状态：`PARTIAL`。
- 根因：StickS3 的 QEMU 面板没有覆盖默认 `read-id=0x7683`。M5GFX 在
  LGA56 探测中先尝试 AtomS3R；该 ID 被解释为 ST7735S，应用因此按
  128×128 而不是 135×240 ST7789 初始化。
- 改动范围：仅 StickS3 面板模型的 `read-id`，值设为 ST7789 系列
  `0x00000081`；同时保留既有 135×240、偏移 `52/40` 和按键 GPIO 11/12。

## 证据

### 修复前

```text
ST7789 source application requested M5.Display.setRotation(1)
QEMU SPI init observed ST7735S sequence: B1, B2, B3, B4, C0...
first panel windows were 128x128
web frame contained only a clipped fragment of the intended 240x135 UI
```

### 修复后

```text
QEMU SPI init observed ST7789 sequence: B7, BB, C0, C2, C3, C4, D0...
complete WiFi carousel rendered with myssid, RSSI and key hints
B press changed the frame to "Connecting..."
next state rendered "WiFi connected!"
NTP state rendered "NTP failed"
```

### 执行

- 构建：`ninja -C .work/M5StopWatch-QEMU/build/qemu/build qemu-system-xtensa`
- 平台回归：146 tests，`OK`
- UIFlow2 定向回归：`sticks3-peripherals`，`PASS`
- 覆盖率与目录检查：`RUNTIME_COVERAGE_OK`、`PERIPHERAL_CATALOG_OK`
- QEMU patch：`git apply --reverse --check` 通过

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | PASS | QEMU 增量构建成功 |
| flash | PASS | 社区镜像完成校验并启动 |
| transport | PASS | SPI 面板命令与 QMP 按键注入均到达设备 |
| device_response | PASS | 按键触发连接流程；Wi-Fi 关联成功 |
| data_behavior | PARTIAL | NTP 失败，公网时间数据面未闭环 |
| visual_or_physical | PASS（模拟器） | 完整 240×135 横屏界面和按键状态切换可见 |
| real hardware | NOT RUN | 本轮只有 QEMU 环境 |

## 验证边界

NTP 失败与本次显示修复是两个独立问题。当前证据只能说明 Wi-Fi 扫描、
认证和关联成功；没有证明 NTP 请求到达公网服务器，也不能据此宣称真实
StickS3 的网络或显示行为。真实硬件验证仍为 `NOT RUN`。

## 风险与回滚

修改仅影响 StickS3 模拟器的面板身份。回滚方法是反向应用
`0021-sticks3-st7789-panel-id.patch` 并重建 QEMU。该操作不涉及真实设备、
固件擦除或外部发布。
