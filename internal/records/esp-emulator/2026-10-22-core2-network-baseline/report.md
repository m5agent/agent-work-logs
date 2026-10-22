# Core2 网络数据面与 radio 基线报告

## 1. 背景

Core2 是非 Tab5 设备中公开固件数量第二高的型号，也是当前非 Tab5 网络
覆盖的最后一个芯片族。已有 QEMU `m5core2` 能运行显示、触摸、音频和电源
外设，但网络状态没有验证。目标是把三个问题分开：

1. QEMU user-mode 网络和 classic ESP32 NIC 数据面是否可用；
2. stock UIFlow2 WiFi 路径实际停在哪里；
3. stock UIFlow2 BLE 路径实际停在哪里。

## 2. OpenETH 数据面

新增 `tests/network/core2_openeth/`，编译 classic ESP32 ESP-IDF fixture，
显式启用：

```text
CONFIG_ETH_USE_OPENETH=y
esp_eth_mac_new_openeth()
```

QEMU 重建启用 libslirp user backend。运行结果：

```text
CORE2_OPENETH_START
GOT_IP <libslirp-guest-address>
CORE2_OPENETH_HTTP: status=200 content_length=1048576
CORE2_OPENETH_TRANSFER: bytes=1048576 expected=1048576 complete=1
CORE2_OPENETH_RESULT: PASSED
```

镜像 SHA-256
`d331f40f67eaed894dabc122be73986d8d2041189cb7c3e6878cfbb5d8acc041`。
该证据只属于 Ethernet，`wifi_claimed=false`。

## 3. Stock UIFlow2 WiFi 基线

`tests/uiflow2/core2_radio_probe/` 仅替换官方 Core2 UIFlow2 v2.5.3 的
`/boot.py` 和 `/main.py`，调用真实
`network.WLAN(network.STA_IF).active(True)`。

`active(True)` 进入后发生：

```text
PC       0x402f5b4d
EXCVADDR 0x60033c00
```

符号化结果：

```text
0x402f5b4d register_chipv7_phy
0x4028a56d esp_phy_load_cal_and_init
0x4028a639 esp_phy_enable
0x4028f12d esp_phy_enable_wrapper
0x402cf155 wifi_hw_start
```

反汇编显示：

```text
402f5b47  l32r a5, ... (60033c00)
402f5b50  l32i.n a5, a5, 0
```

即固件在 PHY 初始化第一条私有寄存器读取就碰到未映射地址。没有 ELF 也能
从 PC 和寄存器 dump 确认故障族，但精确到驱动行需要匹配 ELF。

## 4. Stock UIFlow2 BLE 基线

独立 probe 调用 `bluetooth.BLE().active(True)`，得到：

```text
PC       0x402fa307
EXCVADDR 0x3ff7120c
```

符号化结果：

```text
0x402fa304 btdm_app_ref_init
0x402faa6c btdm_controller_task
```

反汇编在 `btdm_app_ref_init` 第一条寄存器访问处读取 `0x3ff7120c`。后续
controller task 还使用 `0x3ff71000`、`0x3ff7100c`、`0x3ff71018`、
`0x3ff71200`、`0x3ff718`、`0x3ff51110` 等 BT 控制器/coex 地址，说明仅
补一个寄存器页仍不足。

## 5. 可复现性修正

QEMU `if=mtd` 是可写 flash。WiFi probe 的同一输入镜像在一次运行后从
`09ce4b...` 变为 `7f5a9a...`，证明确实发生 NVS/状态写入。两个 runner
现在都：

- 先复制 session-isolated firmware；
- 每次 radio retry 再复制独立 flash；
- 记录运行前后 SHA；
- 只在确实进入 `main.py` 后，才把后续 panic 归属 radio。

Core2 `-m 0` 仍会偶发在进入 `main.py` 前 cache panic。BLE 基线第 1 次
启动未进入 main，第 2 次成功进入后才在 BT controller 地址 panic；runner
保留两次独立日志，避免把已有启动不稳定误判为 BLE 失败。

## 6. 移植判断

### BLE

需要两部分：

1. BT controller 初始化/时钟/coex 寄存器状态机；
2. HCI 边界或 controller data plane，接 Bumble/虚拟 controller。

如果能稳定在 VHCI 边界拦截，首个可验证的 LE advertise/GATT prototype
约 `6–10` engineer-days；覆盖多版本 UIFlow/ESP-IDF 还要追加回归。

### WiFi

需要 classic ESP32 PHY、WiFi MAC、私有寄存器/中断和帧数据面。只把
`0x60033c00` 等地址映射为可读零会继续在下一寄存器或 PHY calibration
失败，属于错误验证，不应实现。

首个单 STA + DHCP + TCP prototype 初步估计 `10–15` engineer-days；
达到 broad firmware compatibility 更接近 `3–5` weeks。该数字是工程估算，
不是交付承诺。

## 7. 验证等级

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | PASS | classic ESP32 OpenETH 与 radio probe 镜像构建成功 |
| transport | PASS | OpenETH DHCP、TCP/HTTP 1 MiB 完整传输 |
| device_response | PASS | HTTP 200、length 与完整 body 校验 |
| data_behavior | PASS | OpenETH case 的数据面有 guest 端完成标记 |
| stock WiFi | FAIL | `register_chipv7_phy` 首访未映射 PHY 地址 |
| stock BLE | FAIL | `btdm_app_ref_init` 首访未映射 BT controller 地址 |
| visual_or_physical | NOT RUN | 本记录不验证真机 radio 或物理射频 |

## 8. 边界与回滚

- 全部结果都是模拟器证据，不是真机 PASS。
- OpenETH 不是 WiFi，也不能用于宣称 stock Core2 联网。
- 未验证真实射频、RF calibration、功耗、手机互操作或公网服务。
- 回滚源码时 revert `5f90869`、`ff41398`、`4cff362`。
