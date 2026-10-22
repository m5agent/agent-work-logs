# Core2 OpenMAC stock WiFi 扫描 bring-up 报告

## 背景

- 来源：用户要求把非 Tab5 设备持续推进到完整 WiFi/BLE，而不是只验证
  UIFlow probe 或静态寄存器；
- 原有现象：Core2 stock UIFlow2 在 `register_chipv7_phy` 访问
  `0x60033c00` 时 panic，BLE 在 `btdm_app_ref_init` 处 panic；
- 目标：找到可复用的经典 ESP32 WiFi MAC/PHY 实现，验证能否在现有 M5
  QEMU board lane 中启动真实 `network.WLAN` 数据路径。

## 结论

- 状态：`PARTIAL`；
- 关键判断：OpenMAC 的 WiFi 设备可以作为 QEMU 9.2.2 的经典 ESP32
  MAC/PHY bring-up 起点；
- 已完成：stock UIFlow2 WiFi active 和 scan；
- 剩余阻塞：association 后 DHCP data frame 的 AP→user-net 转换会崩溃；
- BLE 没有被该补丁覆盖。

## 上游与改动

上游：

- repository：`https://github.com/esp32-open-mac/qemu`
- commit：`47ff9135c3f8890c9d93a2775eb4e5f6d8e65c04`
- commit message：`Implement undocument wifi registers, get AP mode working`

补丁：

```text
patches/qemu-core2-openmac-wifi/0001-esp32-openmac-wifi-model.patch
```

改动包括：

- ESP32 ANA/FE/PHY-A 寄存器模型；
- WiFi MAC MMIO、DMA descriptor 和 IRQ 路径；
- 802.11 beacon/probe/auth/association 帧生成；
- `myssid` 测试 AP；
- WiFi MMIO 的 APB alias；
- 适配 QEMU 9.2 `qemu_new_nic()` 签名；
- 去除会影响 Core2 cache 启动的 upstream interrupt-raw 改动。

## 验证过程

### QEMU build

在隔离临时 source copy 中执行：

```bash
../configure --target-list=xtensa-softmmu \
  --disable-docs --disable-werror --enable-slirp --enable-gcrypt
ninja qemu-system-xtensa
```

结果：build `PASS`，生成 QEMU 9.2.2 `qemu-system-xtensa`。

### Stock UIFlow2 scan

测试镜像只替换 Core2 UIFlow2 LittleFS 中的 `/boot.py` 和 `/main.py`：

```python
station = network.WLAN(network.STA_IF)
station.active(True)
results = station.scan()
```

运行参数：

```text
-m 0
-M m5core2
-nic user,model=misc.esp32_wifi,id=wifi0
```

harness attempt：

```text
CORE2_WIFI_MAIN_START
CORE2_WIFI_OBJECT_READY
CORE2_WIFI_ACTIVE True
CORE2_WIFI_SCAN_BEGIN
CORE2_WIFI_SCAN_OK 3
CORE2_WIFI_RESULT: PASSED
```

另外三次独立运行也都返回 `CORE2_WIFI_SCAN_OK 3` 和
`CORE2_WIFI_RESULT: PASSED`。合计 `4/4 PASS`。

QEMU 侧同时输出：

```text
QEMU: Received probe request!
QEMU: sending beacon for AP myssid
QEMU: sending beacon for AP Open Wifi
QEMU: sending beacon for AP Zeus WPI
```

这证明 scan 不是 Python fake，也不仅是 PHY-ready 寄存器；guest 实际发出
802.11 management frame，QEMU AP 实际返回 beacon/probe response。

### Association 与 DHCP 边界

使用 connect-only 临时探针时，QEMU 侧观察到：

1. authentication request；
2. authentication response；
3. association request；
4. association response；
5. guest 第一个 DHCP discover。

在把 DHCP discover 从 802.11 数据帧转换为 Ethernet 并交给 user-net 时，
QEMU 以 SIGSEGV 退出。serial 在崩溃前只打印到初始 `1001` 状态，因此不能
声称 DHCP 或 IP 连接。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | `PASS` | QEMU 9.2.2 临时构建通过；patch apply check 通过 |
| transport | `PASS` | guest 发 probe，QEMU 返回 beacon/probe response |
| device_response | `PASS` | stock `network.WLAN.scan()` 返回 3 个 AP |
| data_behavior | `PARTIAL` | association 管理帧交换完成；DHCP 转换崩溃 |
| visual_or_physical | `NOT RUN` | 原 board lane 显示未在本轮合并到新 WiFi build |
| real hardware | `NOT RUN` | 没有真机操作 |

## 验证边界

- 该 patch 尚未应用到默认 `.work/M5StopWatch-QEMU`，只是可选 patch；
- 默认 Device Service 不加载该补丁，Core2 仍是 `not-supported`；
- 当前 AP 使用硬编码 `myssid`，不是完整的用户配置 SoftAP；
- 当前 WiFi 模型不是完整 PHY 射频、安全握手或恶意固件沙箱；
- 未验证 BLE、DHCP、IP、DNS、TCP、HTTP、重连、WPA/WPA3 或真实射频；
- 本轮证明的是 simulation-only stock guest 路径，不是真机 PASS。

## 风险与回滚

- patch 来自 QEMU 8.0 时代 fork，已手动适配 QEMU 9.2，仍需继续审查线程、
  DMA 边界和长稳性；
- 第一个明确风险点是 DHCP data frame 导致 QEMU 进程崩溃；
- patch 可在 QEMU checkout 中 reverse apply；
- 无真机烧录、擦除或不可逆操作。
