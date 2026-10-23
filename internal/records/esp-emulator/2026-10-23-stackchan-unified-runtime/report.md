# StackChan unified QEMU runtime 报告

## 背景

- 来源：用户要求继续把热门 M5Stack 设备推进为同一 lease、同一固件、
  同一 QEMU guest 内同时运行板级外设、WiFi 和 BLE 的完整模拟机。
- 前序：StickS3、CoreS3、Cardputer ADV、StopWatch、AtomS3R、
  PaperColor 和 PaperMono 已按同一契约完成。
- 目标：StackChan 使用一个完整 16 MiB 镜像，同时证明显示/触摸、相机、
  传感器、电源/IO、RTC、舵机、音频、NFC、IR、WiFi HTTP 和外部 BLE GATT。

## 结论

- 状态：`PASS`，scope 为 `simulation-only-not-hardware-validation`。
- QEMU UART2 之前没有连接第三个 serial chardev。guest 发出的 HCI
  command 能被文件 serial 捕获，但 Bumble controller 的回复无法返回，
  NimBLE 约 1.6 秒后报 `HCI wait for ack returned 19`。
- StackChan 的 UART1 GPIO6/7 已用于双 SCS 舵机。HCI 使用 UART2
  GPIO31/32，避免与相机 DVP GPIO47/48、音频 WS33、显示、I2C、SD、
  IR、NFC 和舵机冲突。
- BMI270/BMM150 在 `M5.begin()`/驱动配置时会重置预启动 QOM 状态。
  runner 与 Device Service 因此在
  `UNIFIED_STACKCHAN_IMU_CONFIG_READY` 标记暂停 guest，注入 QOM 后再
  resume，确保 guest 读到注入状态。
- WiFi 使用 QEMU ESP32-S3 MAC/DMA 和单固定信道开放虚拟 AP；BLE 使用
  UART2 H4 offload 到外部 Bumble controller/peer。两者都在同一 guest。

## 根因与修正

### QEMU UART2

`hw/xtensa/esp32s3.c` 中 UART2 的 property alias 和 chardev 映射被注释，
`qdev_prop_set_chr()` 没有执行。新增可重放 patch：

```text
patches/qemu-m5stack-peripherals/0021-esp32s3-uart2-chardev.patch
```

只有 `serial_hd(2)` 存在时才连接 UART2，保持仅使用一两个 serial 的既有
machine 行为不变。QEMU 增量重建后，外部 Bumble 首次运行即完成 GATT。

### QOM 初始化时序

最初把传感器值在 CPU continue 前写入，但 BMI270 初始化会覆盖这些值。
standalone 测试增加 guest 端 500 ms 窗口，在真实初始化完成后由 QMP
`stop -> qom-set -> cont`。Device Service 使用同一标记执行自动注入。

### 构建

UIFlow2 StackChan `hciuart` variant 的 app 和文件系统构建成功。中途一次
`lv_mp.c` 为 0 字节的生成文件导致链接失败；该文件由 `gen_mpy.py`
重建后完整链接成功，后续增量构建稳定。

## 改动范围

- 新增 `tests/uiflow2/unified_stackchan/` 探针、runner、镜像合成器和证据；
- 新增 `uiflow2-stackchan-unified` Device Service profile、HTTP 18087、
  UART2 HCI 配置、自动 QOM 注入、麦克风/IR 输入与 evidence 保留；
- 增加 StackChan runtime state、coverage、OpenAPI、设备目录和运行时文档；
- 新增 QEMU UART2 chardev patch；
- 源码提交
  `01e1281fcfeecab162c03674c373a014e6df3f81` 已推送到公开仓库
  `m5agent/m5stack-esp-emulator` 的 `main`。

## 构建环境

```text
macOS Apple Silicon
ESP-IDF 5.5.4
UIFlow2 2.5.3
QEMU 9.2.2 worktree da100c909249926b9f4458f18e4f2d216d08f51a
UIFlow2 board M5STACK_StackChan
variant hciuart
```

关键 HCI 配置：

```text
CONFIG_BT_CONTROLLER_DISABLED=y
CONFIG_BT_NIMBLE_TRANSPORT_UART=y
CONFIG_BT_NIMBLE_TRANSPORT_UART_PORT=2
CONFIG_BT_NIMBLE_UART_RX_PIN=31
CONFIG_BT_NIMBLE_UART_TX_PIN=32
CONFIG_BT_NIMBLE_HCI_UART_BAUDRATE=921600
CONFIG_BT_NIMBLE_HCI_UART_FLOW_CTRL=0
CONFIG_ESP_INT_WDT_TIMEOUT_MS=10000
```

构建命令：

```bash
source .work/esp-idf-v5.5.4/export.sh
make BOARD=M5STACK_StackChan \
  BUILD=build-M5STACK_StackChan-hciuart \
  CMAKE_ARGS="-DMICROPY_BOARD_VARIANT=hciuart -DUSER_C_MODULES=$PWD/cmodules/cmodules.cmake" \
  build
make BOARD=M5STACK_StackChan \
  BUILD=build-M5STACK_StackChan-hciuart \
  CMAKE_ARGS="-DMICROPY_BOARD_VARIANT=hciuart -DUSER_C_MODULES=$PWD/cmodules/cmodules.cmake" \
  fs
```

## 镜像

```text
base image: 9e6e8066ee317691556c4758911a0345ed4e62398f461b364bb90a147c6db5f9
bootloader: 4b3327630a8d3cf32b21e10c0c56ce05897c35edd1ed4de49a3261bde3aa8676
partition:  5ffb11596e648a378ec1c637c646f428a64062620e12552e8c246aa48b1e3688
app:        1f833ca1d7ed1b8e1bd486a0edcb438514aa613d0fbf2bd95c26c8057ca8e13f
system FS:  ea601bca335f113fd3b168bfe78bb38b81a253de17df031d31c7a987c591338d
result:     6ae3db16bc25ab4f2dd64c13ec808100252b51d545a92d1642ae16004d25103e
size:       16777216 bytes
```

完整分段偏移和大小见
[`evidence/image-provenance.json`](evidence/image-provenance.json)。

## 执行

### standalone

一个 `m5stackchan` QEMU、一个 WiFi user-net、一个 Bumble
controller/peer、一个受控 HTTP fixture。runner 使用 `-snapshot`，
避免 guest flash 写入改变源镜像哈希。

连续 `3/3 PASS`。每次检查：

- 320x240 非黑帧，触摸和 Si12T 注入后帧 SHA256 改变；
- QOM 加速度/陀螺仪/磁力计/电源/INA226/LTR553/RTC；
- 双舵机 PING、扭矩、位置写入和回读；
- 麦克风非静音输入与扬声器非静音 PCM；
- GC0308 320x240 153600-byte snapshot；
- ST25R3916 NFC 页读写和 NEC IR TX/RX；
- WiFi scan、关联、DHCP 与受控 HTTP 200；
- Bumble NUS discovery/subscribe/write、guest RX 和 notify ACK。

一次 standalone 尝试被外部 SIGINT 终止，未计为产品失败；相同镜像重跑
后进入连续三次 PASS。

### 外设矩阵

```bash
PYTHONPATH=.work/py python3 tests/uiflow2/run_peripheral_matrix.py \
  --device stackchan \
  --out-dir /tmp/m5-stackchan-matrix-20261023
```

结果：`8/8 PASS`，覆盖 camera、NFC、Si12T touch、RGB、audio、mic、
peripherals 和 servo。

### 平台回归

```text
platform unit tests: 143/143 PASS
RUNTIME_COVERAGE_OK
PERIPHERAL_CATALOG_OK
git apply --reverse --check 0021 patch: PASS
```

### Device Service

完整 16 MiB 镜像经 artifact/firmware API 上传，创建一个
`runtime=qemu-ble` lease：

```json
{
  "device_id": "stackchan",
  "runtime": "qemu-ble",
  "ready_marker": "UNIFIED_STACKCHAN_READY",
  "network": {
    "profile": "uiflow2-stackchan-unified",
    "attempts": 2
  }
}
```

服务只启动一个 QEMU guest，加入一个 ESP32-S3 WiFi NIC、一个 UART2 HCI
连接、一个 Bumble controller/peer 和一个 HTTP fixture。QMP 在 IMU
初始化标记处暂停 guest，注入运行状态后继续。

session `c78f4f325933403c84a13556e411bee6`：

- `/network` 返回 `kind=m5stack-stackchan-unified-qemu-proof`、
  `status=PASS`、`hci_transport=UART2 H4`；
- `/frame.png` 前后 PNG SHA256 改变；
- `/device-state` 返回 power、imu、magnetometer、power-monitor、
  light-proximity、rtc、body-touch 和 io-expander；
- evidence ZIP `16933933` bytes，SHA256
  `67f868ac6202a231f27e5e76740bea30cf6fe8ec1b2171721b5d7e42c98cb133`；
- `stop purge=0` 后会话、末帧和设备态保留。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | PASS | HCI app、system/user FS、完整 16 MiB 镜像 |
| flash | PASS | Device Service 校验完整镜像并复制到 session 隔离 flash |
| transport | PASS | WiFi DMA/DHCP/HTTP、UART2 H4、BLE NUS |
| device_response | PASS | HTTP 200、guest BLE RX、notify ACK、触摸/体感 marker |
| data_behavior | PASS | 帧变化、QOM 传感器/电源、NFC/IR/PCM/舵机回读 |
| visual_or_physical | PASS | 320x240 非黑帧与输入后状态改变；仅仿真 |
| review | PASS | 143/143 单测、coverage/catalog/profile/patch 校验 |
| delivery | PASS | 源码 `01e1281` 已推送公开 `main` |

## 验证边界

- 没有真机执行，不满足外部公开发布所需的实机验证门。
- 公网 DNS、TLS 和任意 Internet 访问未验证；DHCP 与受控 HTTP 只证明
  QEMU user-net 到本地 fixture 的数据面。
- WiFi 为单固定信道开放 AP；没有 WPA2/WPA3、多信道或 RF 模型。
- BLE 为 HCI-UART offload 加外部 Bumble，不是原生 ESP32-S3 controller/radio。
- GC0308 是确定性仿真帧；没有真实光学链路、曝光或噪声验证。
- 舵机只验证协议和位置回读，没有机械角度/负载/反馈测量。
- 串口中的 `transport_ws` 关闭错误不参与 PASS 判定；本次没有把该日志
  外推为公网可用。
- 当前里程碑 full 67-case matrix 未由本记录重跑。

## 风险与回滚

- GPIO31/32 固定给 HCI UART；后续若与其他外设复用，需要同步修改固件、
  QEMU serial 映射和测试。
- QEMU UART2 在存在第三个 serial 时才启用，不影响只有一两个 serial 的
  既有 machine。
- 回滚源码提交：
  `01e1281fcfeecab162c03674c373a014e6df3f81`。
- 本记录未执行不可逆硬件操作。
