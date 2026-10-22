# Cardputer ADV UIFlow2 同实例 WiFi/BLE 验证报告

## 背景

Cardputer ADV 的公开 CSI Radar 固件此前停在 board 自检，不能据此判断
radio 是否可用。本轮使用同源 UIFlow2 源码、仅开启 UART REPL 的测试构建
直接验证 WiFi 和 BLE。

## 结论

- WiFi 关联/DHCP：`PASS`
- BLE server、Bumble GATT 写入、guest 接收：`PASS`
- Device Service 同镜像复现：`PASS`
- 原厂业务应用和真机：`NOT RUN`

UART REPL 修改仅用于测试可观测性，源文件在构建后恢复。

## 证据

```text
UIFlow2 commit: db526eccc003335a89c3237112fcf2d1eb2d0904
board: M5STACK_CardputerADV
base sha256: e4f10bc9ce972c357df067eb80db968430b58224f01e0b9b1d2d8162a50bbede
test image sha256: 8d71d09ab628e22d2189cd259e119b8b58636e1a928ab8a9fadb171dbff96df4
test image bytes: 8388608
elf sha256: 584b2b4a27eef76f2b1082a7ba04eba1c6f51ac23b25276a3a0f84604a237f94
elf bytes: 46185836
```

Device Service：

```text
session_id = 2edb59638a054495bb01b243b64ddfde
state = stopped
error = null
network.status = PASS
```

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | `PASS` | UIFlow2 Cardputer ADV UART-REPL 构建成功 |
| flash | `PASS` | 8 MiB 镜像由 runner 和 Device Service 加载 |
| transport | `PASS` | WiFi/DHCP 和 BLE HCI/GATT write |
| device_response | `PASS` | `BLEUARTServer` 接受外部 Bumble 写入 |
| data_behavior | `PASS` | guest 收到 BLE payload |
| visual_or_physical | `NOT RUN` | 不验证屏幕和键盘 |
| real hardware | `NOT RUN` | 无真机操作 |

## 验证边界

UIFlow2 网络 PASS 不代表公开 CSI Radar 固件的 M5Unified 板级自检已修好。
后者仍要单独验证 ST7789、TCA8418、GPIO/I2C 和 board detection。

## 风险与回滚

- UART REPL 是测试配置；
- probe 替换了用户脚本；
- 源码能力声明回滚可撤销 `fba1fb1`。
