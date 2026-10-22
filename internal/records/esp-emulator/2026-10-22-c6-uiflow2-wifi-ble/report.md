# ESP32-C6 UIFlow2 WiFi/BLE 移植报告

## 背景

用户要求优先推进非 Tab5 热门设备的 WiFi/BLE 链路，使用 UIFlow/UIFlow2 或公开固件
做设备级验证，并通过 Device Service 暴露可重复会话。此前 C6 UIFlow2 在
`esp-emu` 中只输出 ROM 日志，容易误判为 ROM 后启动失败。

## 诊断

对照实验使用同一 UIFlow2 镜像：

1. QEMU `esp32c6` 能进入应用并执行 `network.WLAN`；
2. `esp-emu` 的 UART0 只显示 ROM；
3. 用匹配 NanoC6 ELF 连接 GDB 后，应用已经进入 `app_main`、`mp_task`、
   `mp_init` 并执行 `boot.py`；
4. 任务栈停在 `mp_hal_stdout_tx_strn -> ulTaskGenericNotifyTake`，等待
   USB-Serial/JTAG TX 完成通知；
5. 将 `esp-emu` console 显式切到 `usb-jtag` 后，完整应用日志立即出现。

根因不是 ROM、FreeRTOS、WiFi 或 PSRAM，而是 C6 UIFlow2 的 stdout 通道选择。

## 实现

- 在设备矩阵中为 NanoC6、Nesso N1 声明 `network_console: usb-jtag`；
- Device Service 的 `generic-observe` 默认读取设备级 console；
- `generic-observe --ble` 启动外部 Bumble peer，PASS 需要 GATT 发现、订阅、
  write 和 guest 侧接收；
- BLE 模式强制要求匹配 ELF，因为 `esp-emu` 通过 ELF 建立 HCI 符号拦截；
- UIFlow2 probe 增加 `--ble`、`--elf`、console override 和 WiFi/BLE 共用脚本；
- build provenance 记录 base、镜像、probe 文件集合和各自 SHA256，
  `--skip-build` 不允许用当前矩阵路径伪造来源；
- Core2 OpenETH runner 增加 QEMU/libslirp/user-netdev preflight。

## 执行

### NanoC6 官方镜像 WiFi

- 基础镜像 SHA256：`f6efc24d96f7b9a97684e63f764ef44b4357556d9b07dec4c1c67eb3d9153ecf`
- 设备 console：`usb-jtag`
- WiFi 关联、DHCP、最终 marker：PASS

### 同源 UIFlow2 WiFi+BLE

NanoC6：

- 完整镜像 SHA256：`1c0282cc22aac98a8f0f6c1ef42a018b3e99bc75683ab84a8848de1566ac44b4`
- ELF SHA256：`48dfae8ca2b817170cc2c3cf0f34ae8196632623bfdcdfb0ad098d63608129a0`
- markers、Bumble GATT、guest receive：5/5 PASS

Nesso N1：

- 完整镜像 SHA256：`d41d18ae01a1cb8a8eb4bc458d6ae0b7f60aaf2a7d9e815d8105adca32497a98`
- ELF SHA256：`2aadfc9b6cf9ae299b957df5efa55bafbb078432b99d34895c99edefbf4610d5`
- markers、Bumble GATT、guest receive：5/5 PASS

### Device Service

使用上传的 NanoC6 4 MB 完整镜像和匹配 ELF 创建 `runtime=network` 会话。
服务自动从设备矩阵选择 `usb-jtag`，以 `generic-observe` 执行 WiFi+BLE。

```text
session: 48e27f5fb7b44c69852b99993787fa78
status: PASS
duration: 17.561 s
checks: marker:1, marker:2, marker:3, ble_probe, ble_device_to_host
```

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | PASS | NanoC6/Nesso N1 UIFlow2 构建、完整镜像和 ELF 均生成 |
| transport | PASS | WiFi scan/关联、DHCP、BLE GATT 写和 guest 回调 |
| device_response | PASS | `BLEUARTServer` 对 Bumble peer 完成 NUS 交互 |
| data_behavior | PASS | host 写入 `M5_LANE` 后 guest 输出接收内容 |
| visual_or_physical | NOT RUN | 本轮不验证屏幕或板级外设 |
| delivery | PASS | 源码提交 `90b56ca` 已推送 GitHub |
| 真机 | NOT RUN | 没有连接或烧录真实 DUT |

## 验证边界

- UIFlow2 的 `boot.py`、`main.py` 被测试 probe 替换，不证明原厂业务应用联网；
- 网络与板级 QEMU 外设仍是分开的两条证据路径；
- 结果不证明 RF 校准、天线、TLS、公网稳定性或手机互操作；
- BLE 仅覆盖 UIFlow2 `BLEUARTServer` / NUS GATT 路径，不覆盖 Classic Bluetooth；
- Core2 classic ESP32 WiFi/BLE 需要独立的 PHY/MAC 与 BT controller 模型。

## 风险与回滚

新增字段均为向后兼容配置；移除 `network_console` 会回到 `auto`。若需关闭
通用固件 BLE，撤销 `generic-observe --ble` 路径即可。测试使用隔离虚拟 Flash，
不修改源固件文件。
