# CoreS3 UIFlow2 同实例 WiFi/BLE 验证报告

## 背景

- 来源：当前目标要求从热门非 Tab5 设备继续推进 WiFi/BLE；
- 现象：原厂 CoreS3 UIFlow2 镜像在 `esp-emu` 中只显示
  `i2c.master: this port has not been initialized`，未出现网络 probe marker；
- 目标：区分 board/peripheral、console 和 radio 三层，完成同一实例验证。

## 结论

- 状态：CoreS3 WiFi+BLE 数据面 `PASS`；真机 `NOT RUN`；
- 根因：原厂镜像关闭 UART REPL，marker 不可观测，而不是 I2C 导致应用
  停止；
- 改动范围：测试构建仅开启 `MICROPY_HW_ENABLE_UART_REPL`；产品源码未改。

### 纠正记录

此前把缺少 marker 和 UART0 的 `i2c.master` 日志解释为板级初始化阻塞。
后续证据表明：

1. 启动 trace 已创建 `mp_task`、`m5thing_task` 和 `webrepl_task`；
2. `auto` 与 `usb-jtag` console 对照仍看不到 Python marker；
3. 同源 UIFlow2 `release/2.5.3` 仅开启 UART REPL 后，marker 立即可见；
4. 同一测试镜像完成 WiFi 和 BLE 数据面。

因此 `i2c.master` 是非致命日志，不能单独作为“应用未启动”或网络失败证据。

## 证据

### 构建

UIFlow2 checkout：

```text
commit: db526eccc003335a89c3237112fcf2d1eb2d0904
tag: release/2.5.3
board: M5STACK_CoreS3
```

测试构建修改：

```diff
#define MICROPY_HW_ENABLE_UART_REPL         (0)
#define MICROPY_HW_ENABLE_UART_REPL         (1)
```

构建命令：

```bash
source .work/esp-idf-v5.5.4/export.sh
make -C .work/uiflow-core2-2.5.3/m5stack \
  BOARD=M5STACK_CoreS3 BUILD=build-M5STACK_CoreS3-uart -j8
```

构建完成后源文件已恢复为 0，源码 checkout 的该文件保持干净。

### 直接 runner

- 基础固件 SHA256：
  `14ff83cf0d35923110397132b9dbc2e658287a1a69253100ee7274acd629f89a`
- WiFi+BLE probe 镜像 SHA256：
  `9443de1be81afdcb209abd6f7be80925e1d7c82d735ac231e8396649e838e5f6`
- 完整 ELF SHA256：
  `7cd55913cadeb2d35e0f438d8a586b44a9154606a5fbebfe7c959a36f9ac438c`
- checks：5/5 PASS

完整 ELF 是 BLE/HCI 注入所需。仅 strip 的 ELF 虽然显著变小，但 BLE marker
和 GATT 注入失败；`--strip-debug` 也未恢复该行为。因此没有用 stripped ELF
作为验证证据。

### Device Service

为支持完整 CoreS3 ELF，Device Service artifact 上限由 64 MiB 调整为
96 MiB。完整 ELF 为 `80,206,696` bytes，经服务上传成功。

Session：

```text
24b9e032d5d846368bfb01c6a209c904
```

结果：

```text
state = stopped
error = null
network.status = PASS
marker:1 = true
marker:2 = true
marker:3 = true
ble_probe = true
ble_device_to_host = true
```

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | `PASS` | UIFlow2 CoreS3 UART-REPL 测试构建成功 |
| flash | `PASS` | 16 MiB 测试镜像由直接 runner 与 Device Service 加载 |
| transport | `PASS` | WiFi association、DHCP、BLE HCI/GATT write |
| device_response | `PASS` | `BLEUARTServer` 接受外部 Bumble 写入 |
| data_behavior | `PASS` | guest 输出 BLE 接收标记 |
| visual_or_physical | `NOT RUN` | 本轮不验证屏幕和实体输入 |
| real hardware | `NOT RUN` | 仿真不能替代真实射频验证 |

## 验证边界

- UART REPL 是测试观测配置，不是量产 UIFlow2 配置；
- probe 替换了 `boot.py`/`main.py`，不能据此证明原厂业务应用网络行为；
- WiFi/BLE PASS 只覆盖 `esp-emu` 的模拟 MAC/PHY、SoftAP、DHCP 和 HCI/GATT；
- 未验证真实射频校准、天线、功耗、安全性和手机互操作。

## 风险与回滚

- 96 MiB 上传上限只放宽 artifact，仍要求显式上传和 SHA256；
- strip 会改变 esp-emu 的 BLE/HCI 可用性，调用方不应把 stripped ELF 当
  等价产物；
- 回滚源码能力声明可撤销 `73047ab`，文档可撤销 `165f111`。
