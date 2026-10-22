# MotoNav StopWatch 模拟器启动与显示路径硬化报告

## 背景

MotoNav v7.12.3 的同一个 StopWatch 固件制品：

- SHA256：`5bc809af778e654293e5de0c980884a26c147904594c0e0ea3aae1483fab2831`
- 大小：`1,731,008` bytes

在真实 StopWatch 上已经显示 MotoNav UI；在 Device Service 的虚拟 StopWatch 上持续为
711-byte 黑帧，串口反复出现 `nvs_open failed`、`assert failed: 0x42047c4f`、core dump 和 reboot。

本轮目标不是重新猜板级原因，而是对同一镜像做启动阶段拆解，找出模拟器与真实 SoC/面板之间的
可验证行为差异，并在不修改固件的前提下修复模型。

## 方法

1. 将 `app0` 的载入地址和 flash 偏移映射到反汇编 VMA。
2. 对 `0x42047c4f` 及 ROM backtrace 做符号和源码路径还原。
3. 用 QMP/GDB 在 guest 停止点读取 PC、寄存器和基带寄存器。
4. 对同一 StopWatch machine 做 reference UIFlow2 与 MotoNav 的 SPI/I2C 事务对照。
5. 每次只补一个明确的硬件端点，重建 QEMU 后重新运行同一固件。
6. 最后执行平台单测、契约检查、StopWatch 设备组与 reference 回归。

## 根因

### 1. NVS 日志不是黑屏根因

真机与模拟器都有：

```text
begin(): nvs_open failed: NOT_FOUND
```

真机随后正常显示 UI，因此这条日志只能证明 preferences namespace 不存在，不能证明应用停止运行。

### 2. BT low-power divider 寄存器缺失

`assert failed: 0x42047c4f` 对应 `btdm_low_power_mode_init()` 中的：

```c
assert(select_src_ret && set_div_ret);
```

固件写入并立即回读：

- `SYSTEM_BT_LPCK_DIV_INT` at `0x600c0028`
- `SYSTEM_BT_LPCK_DIV_FRAC` at `0x600c002c`

旧模型没有实现这两个寄存器，读回始终为 0，因此断言必然触发。

修复后 trace：

```text
[clk] rd 028 -> 00000000
[clk] wr 028 <- 00000028
[clk] rd 028 -> 00000028
```

### 3. RWIP control/ID/time 握手缺失

后续停止点分别位于：

- `0x60031000` 的 bit31 busy 命令位永不清除；
- `0x60031004` 的基带 ID 读成 0，而控制器要求 `0x09001b00`；
- `0x6003101c` 的 `r_rwip_time_get()` 采样 busy 位永不落下。

修复模型行为：

- control transfer 同步完成，bit31 回读清除，低 31 位保留状态；
- 基带 ID 返回 `0x09001b00`；
- RWIP time 按 312.5 us half-slot 从 QEMU virtual clock 单调推进并返回 28-bit 值。

### 4. CO5300 只识别一种 QSPI 命令布局

两套通过验证的线上格式：

```text
UIFlow2/reference: 02 00 36 00 [param]
MotoNav:           02 36 00 00 [param]
```

旧 CO5300 模型固定读取 `hdr[2]` 作为命令。MotoNav 因此被解析成 `cmd=00`，每次
`434,316` bytes 的全屏写都没有进入像素路径。模型现在在 `hdr[2] == 0` 时回退到 `hdr[1]`。

## 改动

补丁：

```text
patches/0001-motonav-rwip-and-co5300-framing.patch
```

涉及：

- ESP32-S3 clock register file：保存 BT LP clock divider 并支持回读；
- StopWatch PHY/RWIP stub：busy 自清除、基带 ID、half-slot time；
- CO5300：兼容 UIFlow2 与 MotoNav 两种 QSPI 命令字节位置。

补丁是 `patches/qemu-m5stack-peripherals/0015-...` 的增量，目标 QEMU 基线为
`da100c909249926b9f4458f18e4f2d216d08f51a`，并假定已应用当前 `0003`-`0014` 补丁序列。

## 执行

构建：

```bash
ninja -C .work/M5StopWatch-QEMU/build/qemu/build qemu-system-xtensa
```

Device Service 运行同一 MotoNav 固件后截图：

```text
466x466
nonblack_pixels=18155
unique_colors=36
```

12 秒后再次抓帧，PNG hash 改变，仍为 MotoNav 启动页；串口没有新的 assert/core dump/reboot。

reference UIFlow2 在同一构建上继续显示启动 UI：

```text
466x466
nonblack_pixels=168051
unique_colors=512
```

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | PASS | QEMU target 重建完成 |
| transport | PASS | BT clock readback、RWIP handshake、CO5300 SPI 帧写入均有 trace |
| device_response | PASS | guest 不再进入 `0x42047c4f`、RWIP 或 BLE ID 断言；Device Service 保持 running |
| data_behavior | PASS | BT divider 写后回读一致；MotoNav 全屏帧进入 CO5300 像素路径 |
| visual_or_physical | PASS（模拟器） | MotoNav 启动页与真机可见 UI 对应；reference 继续出帧 |
| review | PASS | platform tests 80/80；runtime/catalog checks OK；StopWatch matrix 6/6 |

真机验证边界沿用 `2026-10-22-motonav-hardware-ui-correction`：真机 UI 为 `PASS_UI`，
完整业务功能为 `NOT RUN`。本轮没有提出新的真机全功能结论。

## 风险与回滚

- 模拟器只能证明目标 firmware path 在 QEMU 模型中已闭环，不能替代完整真机验收。
- BLE 基带模型仍是启动握手与时间源级别，不包含真实 RF、连接、配对或 HID 数据面。
- RWIP time 使用 half-slot 虚拟时基；没有与真实 BLE 事件调度做长周期精度比较。
- 回滚：对补丁执行 `git apply -R` 后重建 QEMU；不会修改固件、flash artifact 或真实设备。
