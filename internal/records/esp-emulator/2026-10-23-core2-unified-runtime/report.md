# Core2 unified QEMU runtime 报告

## 背景

- 前置：9 台 ESP32-S3 已完成一个 lease、一个固件、一个 QEMU guest
  的统一运行时。
- 目标：将 Core2 已有 OpenMAC WiFi、UART1 HCI BLE 和板级外设从独立
  验证 lane 合并到同一个 `m5core2` instance。
- 范围：显示/触摸、AXP2101、INA3221、MPU6886、PCF8563、
  NS4168 扬声器、SPM1423 麦克风、WiFi DHCP/HTTP、外部 BLE NUS。

## 结论

- 状态：`PASS`，scope 为 `simulation-only-not-hardware-validation`。
- 一个完整 16 MiB 镜像在同一个 `m5core2` guest 内完成板级、WiFi 和 BLE。
- WiFi 使用可选 QEMU `misc.esp32_wifi` OpenMAC model；BLE 使用
  UIFlow2 HCI-UART host build、UART1 和外部 Bumble。
- Device Service 通过 `M5_CORE2_RADIO_QEMU` 环境门控启用
  `core2-unified`，并把设备级 network status 标为 `validated`。

## 根因与修正

### QMP 暂停触发 Core2 watchdog

最初沿用 StackChan 的做法：guest 发出
`UNIFIED_CORE2_IO_CONFIG_READY` 后由 QMP 暂停 CPU，写入 QOM，再恢复。
在 Core2 上该路径多次稳定触发：

```text
Guru Meditation Error: Core  1 panic'ed (Interrupt wdt timeout on CPU1)
Rebooting...
```

失败总发生在 board setup 后、Power/外设读取前。将 QOM 注入改为 guest
运行时直接写入，不再 `stop/cont`，app 内保留 1.5 秒初始化窗口。
同一镜像随后连续三次首轮 PASS。

### NIC 选择

Device Service 原先在 `unified=True` 时默认选择 S3 WiFi NIC。Core2
unified 需要 `misc.esp32_wifi`。实现改为优先使用
`network_config["nic"]`，使 S3 与 Core2 使用各自真实 QEMU NIC。

### 音频输入

Core2 麦克风需要 `M5SW_I2S_RX_PCM_FILE`。Device Service 在 Core2
unified 启动前生成确定性 440 Hz/16 kHz PCM，并在 evidence ZIP 中增加
`audio/microphone-source.pcm`；扬声器继续通过 I2S1 输出 PCM。

## 改动范围

- 新增 `tests/uiflow2/unified_core2/` probe、image builder、runner 和证据；
- 新增 `core2-unified` profile、HTTP 18089、Core2 BLE identity、
  runtime state 和 QOM 配置；
- QOM 注入支持 `pause=False`，Core2 不暂停 CPU；
- Device Service NIC 选择改为显式配置文件值；
- coverage、OpenAPI、设备目录和运行时文档更新；
- 功能提交 `0297cf9` 后补了一个 radio 边界 correction，最终源码提交
  `4896046` 已推送到公开 `main`。

## 镜像

```text
base image: b228c0e2d877e77a8a352e917ed84f4da8ea92d15b25e28f431a2999620fe3c4
bootloader: cd4e60e68ac0ec453de480cf307105d8c58d97870517f716220d643283457a56
partition:  90da8a504f2573ac84d25bf057da2bc6921decf7491c35c301d1352a683a11aa
app:        6b69f2588a4574fdb00426f3cb6348fca393c598df361306d050f29b81b53433
result:     d6c377088848f59c66f11563a13ba039be6b5a3b0e4e2ca641ae7b27c682512e
size:       16777216 bytes
```

## 执行

### standalone

一个 `m5core2` QEMU、一个 OpenMAC WiFi user-net、一个 Bumble
controller/peer 和一个受控 HTTP fixture。QEMU 固定 `-m 0`，镜像使用
`-snapshot`。

连续三次均为第一个 attempt PASS。每次检查：

- 320x240 非黑帧，触摸后绿色 `TOUCH PASS` overlay；
- AXP2101 QOM、INA3221 600/60 raw、MPU6886 accel/gyro、PCF8563；
- 麦克风非静音、扬声器 790 KB 左右非静音 PCM；
- WiFi 扫描 3 个 AP、关联、DHCP 和 HTTP 200；
- Bumble NUS 双向 GATT；
- Device Service frame/QOM/evidence。

此前带 QMP stop/cont 的镜像在 3 次内部重试中全部 watchdog crash，
作为负向对照保留在本地日志但未作为产品结论。

### 外设矩阵

`run_peripheral_matrix.py --device core2`：`6/6 PASS`，覆盖
peripherals、audio、mic、power monitor、IMU 和 AXP192 compatibility。

### 平台

```text
platform unit tests: 145/145 PASS
RUNTIME_COVERAGE_OK
PERIPHERAL_CATALOG_OK
```

### Device Service

session `977d0417a21a497f98f60ee9fc3dedb0`：

- `runtime=qemu-ble`、`profile=core2-unified`、attempt 1 PASS；
- `/network` 返回 `status=PASS`、WiFi NIC `misc.esp32_wifi`、
  HCI transport UART1；
- touch 后 PNG SHA256 改变；
- `/device-state` 返回 power、power-monitor、imu、rtc；
- evidence ZIP `3647841` bytes，SHA256
  `290ed26c922860fda2b02eab8fd6a3dfca8cb0a3315e24fc1aabef45843037b0`；
- `stop purge=0` 后历史、末帧和 device state 保留。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | PASS | Core2 HCI app、system/user FS、完整 16 MiB 镜像 |
| flash | PASS | Device Service 校验完整镜像并复制到 session 隔离 flash |
| transport | PASS | OpenMAC WiFi、UART1 H4、I2S0/I2S1、I2C0/I2C1 |
| device_response | PASS | HTTP 200、BLE NUS、touch、WiFi/BLE marker |
| data_behavior | PASS | INA3221/IMU/RTC QOM、扬声器/麦克风 PCM、画面变化 |
| visual_or_physical | PASS | 320x240 非黑帧和触摸 overlay；仅仿真 |
| review | PASS | 145/145 tests、coverage/catalog/profile 校验 |
| delivery | PASS | 源码 `4896046` 已推送公开 `main` |

## 验证边界

- 没有真机执行，不满足外部公开发布所需的实机验证门。
- 公网 DNS、TLS 和任意 Internet 访问未验证。
- WiFi 为 QEMU OpenMAC 测试 AP 集；没有 WPA2/WPA3、RF 或共存模型。
- BLE 为 HCI-UART offload 加外部 Bumble，不是原生 ESP32 controller/radio。
- `-m 0` 和 no-pause QOM 是当前稳定路径；未知固件的 cache/PSRAM 行为仍需
  单独观察，不能宣称 Core2 启动问题已彻底修复。
- full 67-case matrix 未由本记录重跑。

## 风险与回滚

- `core2-unified` 依赖 `M5_CORE2_RADIO_QEMU` 指向包含
  OpenMAC/BT/HCI 路径的 QEMU。
- UART1 GPIO32/33 固定用于 HCI；若固件改作他用需重新审计。
- 回滚源码提交：
  `4896046`。
- 本记录未执行不可逆硬件操作。
