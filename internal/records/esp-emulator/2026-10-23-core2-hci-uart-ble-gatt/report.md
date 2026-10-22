# Core2 HCI-UART BLE GATT 双向数据面报告

## 背景

此前 Core2 的 stock UIFlow2 已能激活内部 classic ESP32 BT controller 并让
`gap_advertise()` 返回成功，但没有外部 peer 观察到连接，也没有 GATT
数据面。用户要求继续推进 WiFi/BLE 的真实数据面，并明确反对通过寄存器
状态或固定回包“骗过固件”。

本工作选择一条可验证的 HCI-offload 路线：

```text
UIFlow2 NimBLE host
  -> UART1 H4 bytes
  -> QEMU ESP32 UART1 FIFO/chardev
  -> Bumble Controller
  -> Bumble LocalLink
  -> second Bumble peer
  -> scan / connect / ATT / GATT
```

## 关键判断与根因

### 1. 镜像必须保留公开 UIFlow2 的 NVS/PHY 状态

只用 bootloader、partition table 和新 app 生成全 `0xFF` 的 16 MiB 镜像时，
UIFlow2 首次启动报告：

```text
OSError: (-4354, 'ESP_ERR_NVS_NOT_FOUND')
```

修正为以公开 Core2 UIFlow2 完整镜像为 base，保留 NVS/PHY，再覆盖
bootloader、partition table 和 app。

### 2. VFS 必须使用 UIFlow2 同源 LittleFS2 layout

通用 `mklittlefs-v1` 写出的 on-disk version 不能被该 UIFlow2 runtime 挂载，
guest 自动进入 `inisetup`，随后尝试默认 WiFi 初始化并崩溃。改用
UIFlow2 checkout 自带的 `tools/littlefs/prebuilt/littlefs2` 后，superblock
与公开镜像一致，`boot.py`/`main.py` 正常执行。

### 3. QEMU flash/interrupt 调度需要测试专用 watchdog 预算

stock `CONFIG_ESP_INT_WDT_TIMEOUT_MS=800` 时，QEMU 的 LittleFS/flash
协作路径可出现 interrupt watchdog。一次 3-run 测试出现 `2/3`，崩溃时两个
guest CPU 都在 idle 路径。

测试构建使用允许范围内最大的 `10000` ms，并保留 watchdog。真实 10 秒
锁死仍会 panic。最终连续 `5/5 PASS`。

### 4. Bumble 标准 HCI handler 缺口

当前 Bumble checkout 将若干标准 opcode 标记为 supported，但没有对应
handler。本次补齐：

- `Read Remote Version Information`：根据 connection handle 返回标准
  command status 与 complete event；
- `LE Set Data Length`：对已存在 LE connection 返回标准成功参数；
- `Host Number Of Completed Packets`：返回标准 command status。

这些 handler 依据 connection 状态执行标准 controller 语义，不是针对
Core2/UIFlow2 固定伪造 HCI 包。

## 改动范围

- 新增 `tests/uiflow2/core2_hci_ble/` runner、probe 和说明；
- UART1 H4 经 TCP chardev 连接 Bumble controller；
- `ble_probe.py` 支持 notify callback、期望 notify 前缀和缺失标准
  command handler；
- runner 保留公开 NVS/PHY、替换 app、使用同源 LittleFS2、输出 hashed
  evidence；
- 文档明确区分 HCI-offload 与原生 ESP32 controller/radio。

## 执行

环境：

```text
macOS Apple Silicon
QEMU 9.2.2
UIFlow2 v2.5.3
Core2 hciuart build
ESP-IDF 5.5.4
Bumble
```

关键构建配置：

```text
CONFIG_BT_CONTROLLER_DISABLED=y
CONFIG_BT_NIMBLE_TRANSPORT_UART=y
CONFIG_BT_NIMBLE_TRANSPORT_UART_PORT=1
CONFIG_BT_NIMBLE_UART_RX_PIN=32
CONFIG_BT_NIMBLE_UART_TX_PIN=33
CONFIG_BT_NIMBLE_HCI_UART_BAUDRATE=921600
CONFIG_ESP_INT_WDT_TIMEOUT_MS=10000
```

运行：

```bash
PYTHONPATH=.work/py python3 tests/uiflow2/core2_hci_ble/run_test.py \
  --attempts 5 \
  --out-dir /tmp/core2-hci-runner-stability-10000
```

## 数据面证据

外部 peer：

```text
FOUND name='M5-CORE2-HCI'
CONNECTED
GATT_DISCOVERED 6e400001-b5a3-f393-e0a9-e50e24dcca9e
SUBSCRIBED 6e400003-b5a3-f393-e0a9-e50e24dcca9e
WRITE M5_CORE2_HCI
NOTIFICATION_OK ACK:M5_CORE2_HCI
PASS
```

guest：

```text
CORE2_HCI_BOOT
CORE2_HCI_MAIN_START
CORE2_HCI_BLE_READY
CORE2_HCI_BLE_RX b'M5_CORE2_HCI'
CORE2_HCI_BLE_ACK_SENT
```

最终结果：

```text
attempt=1 PASS
attempt=2 PASS
attempt=3 PASS
attempt=4 PASS
attempt=5 PASS
status=PASS attempts=5/5
```

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | `PASS` | UIFlow2 HCI-UART app、runner 和文档构建完成；平台 126/126 |
| flash | `PASS` | 完整 16 MiB 镜像在隔离副本中直接启动；不是实机烧录 |
| transport | `PASS` | QEMU UART1 FIFO/chardev 实际承载 H4 HCI 字节 |
| device_response | `PASS` | Bumble controller/link 建立 connection |
| data_behavior | `PASS` | NUS GATT discovery/subscribe/write、guest receive、notify readback |
| visual_or_physical | `NOT RUN` | 本 probe 不验证 UI 或物理射频 |
| real hardware | `NOT RUN` | 无真机射频验证 |

## 验证边界

- 这是 HCI offload，不是原生 ESP32 BT radio/controller 模型；
- `LE Set Data Length` 当前只返回有效标准状态，不声明生产吞吐；
- 未验证 BLE pairing、加密、安全、多连接、长稳和 RF/coexistence；
- 未运行真机，因此不能作为外部真机 PASS；
- 默认 QEMU 构建仍不包含该外部 controller bridge，runner 显式启动；
- QEMU 的 10 秒 watchdog 预算是测试配置，不应作为固件产品配置推广。

## 风险与回滚

- 回滚源码使用
  `git revert ffe7225ded4078122502b74caada2e4302eefc3c`；
- runner 和 Bumble peer 是进程级隔离，不修改用户工作区源码；
- 未执行真机烧录、擦除、写 eFuse 或其他不可逆设备操作；
- QEMU flash 文件为每次 attempt 的独立副本。
