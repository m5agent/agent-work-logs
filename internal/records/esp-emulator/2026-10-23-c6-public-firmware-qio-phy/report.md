# ESP32-C6 公开固件 QIO 与 PHY 启动链修复报告

## 背景

公开固件运行矩阵中，NanoC6 和 Nesso N1 都在网络/UI 之前失败：

```text
qio_mode: Failed to set QIE bit
assert failed: __esp_system_init_fn_init_flash
```

继续定位后确认，失败不属于 WiFi/BLE 应用逻辑，而是 C6 QEMU 的 flash 与
modem clock 模型缺口。

## 根因一：C6 worktree 没有 GD25 status2

ESP32-C6 使用独立的 `qemu-c6` worktree。此前 GD25Qxx QIO patch 只应用在
Xtensa QEMU worktree，因此 NanoC6 的 GD25Q32 仍缺少：

- `WRSR2(0x31)`；
- `RDSR2(0x35)` bit1。

应用 `0016-gigadevice-status2-qio.patch` 后，Evil-NanoC6 不再 reboot loop。

## 根因二：ISSI QE 与 SR2 不一致

Nesso_base 为 16 MiB ISSI `0x9d6018`。trace 显示：

- 固件用 `WRSR(0x01)` byte `0x40` 设置 SR1 QE；
- 随后用 `RDSR2(0x35)` 检查 bit1；
- QEMU 已设置 ISSI `quad_enable`，但 `0x35` 对 ISSI 返回 0。

新增 `0017-issi-status2-qio.patch`，将 modeled QE 状态镜像到 status
register 2 bit1，并支持 ISSI `WRSR2`。

## 根因三：MODEM_SYSCON 未映射

越过 flash 后，Nesso 在：

```text
assert failed: esp_phy_enable phy_init.c:332
(phy_module_has_clock_bits(PHY_INIT_MODEM_CLOCK_REQUIRED_BITS))
```

panic。ESP-IDF C6 的 required mask 是 `0x7E1FF`，读取位置为：

```text
MODEM_SYSCON_CLK_CONF1 = 0x600A9814
```

QEMU 原先只映射 `MODEM_LPCON 0x600AF000`，没有映射
`MODEM_SYSCON 0x600A9800`。

`0003-modem-syscon-clock-bits.patch`：

- 为 C6 modem 增加第二个 0x100 MMIO register file；
- 将 `MODEM_SYSCON` 映射到 `0x600A9800`；
- 对 clk_conf1 保留 `0x7E1FF`，因为 QEMU 不 gate modem clock；
- 其他 syscon register 保持可写。

## 修复后结果

### NanoC6 Evil-NanoC6

before：

```text
QIO/QIE failure
flash init assert
Rebooting loop
```

after：

```text
ESP-ROM -> app
SPIFFS: mount failed
no reboot loop in the 15-second observation
```

session：`8807582b1236494bb8be5c67fcd3de11`

状态：启动链 `PARTIAL PASS`；应用仍因 SPIFFS mount 失败未完成。

### Nesso N1 Nesso_base

before：

```text
flash init assert loop
```

after ISSI patch：

```text
flash/LittleFS reached
esp_phy_enable clock assert
```

after MODEM_SYSCON patch：

```text
flash/LittleFS reached
no esp_phy_enable assert
session remains running
135x240 frame still black
```

最终 session：`909738cbfe1247618b8c438e1e7bd3c5`

serial `534` bytes，观察 45 秒无 panic；但应用没有输出网络或 UI marker。

## 回归

- C6 QEMU 增量编译：PASS；
- Xtensa QEMU m25p80 增量编译：PASS；
- `test_qemu_profiles.py`：`13/13 PASS`；
- NanoC6 外设 external probe：
  `NANOC6_PERIPHERALS PASS rgb_grb=00ff00 button=True`；
- Nesso N1 设备矩阵：`{"PASS": 5}`；
- runtime coverage：`RUNTIME_COVERAGE_OK`；
- peripheral catalog：`PERIPHERAL_CATALOG_OK`；
- 三个 QEMU patch 均可对当前 worktree reverse check。

## Patch 顺序

```text
0001-qemu-c6-m5stack-uiflow2-adapters.patch
0002-nanoc6-board-isolation-gpio.patch
0016-gigadevice-status2-qio.patch
0017-issi-status2-qio.patch
0003-modem-syscon-clock-bits.patch
```

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | `PASS` | 两个 QEMU 目标重建成功 |
| flash/QIO | `PASS` | public NanoC6/Nesso 越过 QIE/flash init |
| PHY clock | `PASS` | Nesso 不再触发 phy_init clock-bits assert |
| existing UIFlow | `PASS` | NanoC6 probe PASS；Nesso 5 PASS |
| public app UI/network | `NOT RUN` | black frame / SPIFFS failure |
| real hardware | `NOT RUN` | 无真机 |

## 风险与回滚

- 回滚源码：
  `git revert 5f78c8e65a24a7137c3e9adc721cf2ed48582ddf`；
- QEMU worktree 可按反向顺序 reverse apply 三个 patch；
- clock mask 是“QEMU 不 gate modem clock”的显式模型语义，不是 guest
  射频实现；
- SPIFFS、PHY firmware 数据面和实际 WiFi/BLE 仍未完成。
