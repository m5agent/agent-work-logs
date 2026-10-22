# StopWatch UIFlow2 同实例 WiFi/BLE 验证报告

## 背景

CoreS3 证明原厂 UART0 的 `i2c.master` 不能单独证明应用失败后，将同一方法
应用于热门 StopWatch：从 UIFlow2 `release/2.5.3` 构建仅开启 UART REPL 的
测试固件，再验证 WiFi/BLE 数据面。

## 结论

- 测试构建：`PASS`
- WiFi 关联和 DHCP：`PASS`
- BLE server、Bumble GATT 写入、guest 接收：`PASS`
- Device Service 同镜像复现：`PASS`
- 真机：`NOT RUN`

构建修改只用于测试可观测性，测试完成后源文件已恢复为 UART REPL 0。

## 证据

```text
UIFlow2 commit: db526eccc003335a89c3237112fcf2d1eb2d0904
board: M5STACK_StopWatch
base sha256: aa554a37e920e5efdbb8f3bdf6c9c84f149f9487670d4b321ba5cdb1223f3d23
test image sha256: c2dbf3425f06810ef6c38d979a1a54c531d7bf0b2f6f993aca92613a169a204f
elf sha256: 587598bafef8d1308d4a29c3380074c3e60a81e2a425b7142d5fe6c4c2a48a15
elf bytes: 55550784
```

直接 runner：

```text
marker:1 = true
marker:2 = true
marker:3 = true
ble_probe = true
ble_device_to_host = true
```

Device Service：

```text
session_id = c41a36a1c98c4973ba526eaddfc7dc76
state = stopped
error = null
network.status = PASS
```

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | `PASS` | 同源 UIFlow2 UART-REPL 测试构建成功 |
| flash | `PASS` | 16 MiB 镜像由 runner 和 Device Service 加载 |
| transport | `PASS` | WiFi/DHCP、BLE HCI/GATT write |
| device_response | `PASS` | `BLEUARTServer` 接受外部写入 |
| data_behavior | `PASS` | guest 收到 BLE payload |
| visual_or_physical | `NOT RUN` | 本轮不验证屏幕和实体输入 |
| real hardware | `NOT RUN` | 仿真结果不能替代真实射频 |

## 验证边界

- UART REPL 测试配置不是量产配置；
- probe 替换用户脚本，不代表原厂业务应用联网行为；
- 未验证真实射频、天线、功耗、手机互操作和安全边界。

## 风险与回滚

- 完整 ELF 是 BLE/HCI 证据的一部分，不能替换为 stripped ELF；
- 源码能力声明回滚可撤销 `f89bdf0`。
