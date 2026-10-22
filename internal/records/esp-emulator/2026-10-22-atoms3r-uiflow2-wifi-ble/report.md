# AtomS3R UIFlow2 同实例 WiFi/BLE 验证报告

## 背景

AtomS3R 官方镜像此前只显示 `i2c.master` 和 WebSocket transport 日志，
没有 probe marker。CoreS3/StopWatch/Cardputer ADV 的后续结果表明，UART
REPL 关闭会掩盖 Python probe；本轮对 AtomS3R 使用相同测试构建。

## 结论

- WiFi 关联/DHCP：`PASS`
- BLE server、Bumble GATT 写入、guest 接收：`PASS`
- Device Service 同镜像复现：`PASS`
- 真机：`NOT RUN`

构建后源文件已恢复到仓库配置。

## 证据

```text
UIFlow2 commit: db526eccc003335a89c3237112fcf2d1eb2d0904
board: M5STACK_AtomS3R
base sha256: 0fcd289602c89841e2b56d5c2eff86806525c3eac8d636052804307bf34f5388
test image sha256: aa5dcfc35c2a14082d19f8b12363e80f827122019c10ad0bc68f236650c92930
test image bytes: 8388608
elf sha256: 8695b676792508ff4a2c310a70410f138238a53330b4ec9a5a08900c84f9e90e
elf bytes: 43032856
```

Device Service：

```text
session_id = a77907210b9b44d5946f4e127bd9125d
state = stopped
error = null
network.status = PASS
```

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | `PASS` | UIFlow2 AtomS3R UART-REPL 构建成功 |
| flash | `PASS` | 8 MiB 镜像由 runner 和 Device Service 加载 |
| transport | `PASS` | WiFi/DHCP 和 BLE HCI/GATT write |
| device_response | `PASS` | `BLEUARTServer` 接受外部写入 |
| data_behavior | `PASS` | guest 收到 BLE payload |
| visual_or_physical | `NOT RUN` | 不验证屏幕和按键 |
| real hardware | `NOT RUN` | 无真机操作 |

## 验证边界

UART REPL 是测试观测配置；probe 替换用户脚本，不代表原厂业务应用联网。
真实射频、功耗、天线和手机互操作均未验证。

## 风险与回滚

源码能力声明回滚可撤销 `0bf06a6`。
