# Core2 8 MiB PSRAM 与文档收敛报告

## 背景

Core2 的硬件档案是 8 MiB PSRAM，但此前 `m5core2` QEMU machine 只暴露
4 MiB QOM memory。固件在 `-m 0` 下仍只能看到 4 MiB 直接映射窗口，因此
manifest capability、文档和实际模型虽然口径一致，却没有覆盖板载容量。

用户同时要求整理当前代码和文档。这里需要区分两类信息：

- 当前事实由 catalog/profile、当前状态、Backlog、代码地图和最新 evidence
  共同描述；
- 旧 4 MiB QOM、早期失败和阶段计划属于带日期的历史记录，不能被继续写成
  “今天的能力”。

## 根因与模型

classic ESP32 的普通 DRAM1 heap 只有 4 MiB 的直接映射窗口。简单把 RAM
region 扩大到 8 MiB 会让 guest 错误地看到一个并不存在的 8 MiB 线性 heap，
也不能执行 PSRAM upper bank 的 bank switch。

本次实现：

1. `m5core2` 的 default memory 和 QOM 可见值提升为 8 MiB；
2. 为每个 CPU 的 DRAM1 建立 128 个 32 KiB page alias；
3. 映射 PRO/APP MMU table 的 DRAM1 区间，按 guest 写入重定向 alias；
4. invalid/out-of-range MMU entry 禁用有效 alias 并启用 illegal trap；
5. 普通 heap 仍为 4 MiB，upper 4 MiB 由 ESP-IDF `esp_himem` 按需 remap；
6. Device Service Core2 runtime memory override 从 4 改为 8，native
   controller 的 `-m 0` 继续解析为 machine default。

QEMU patch：
`patches/qemu-m5stack-peripherals/0030-core2-eight-mib-psram.patch`。

## 执行与结果

### Upper-bank MMU probe

小固件通过 ESP-IDF `esp_himem` API 分配两个不同的 upper physical blocks，
依次映射到同一个 32 KiB virtual window，写入确定性 pattern 后反向 remap
并校验。若 MMU 写入被忽略，后写块会覆盖前块，反向校验必然失败。

三个独立 Device Service lease 均为 `PASS`：

- QOM memory `8,388,608 B`；
- physical himem `4,456,448 B`；
- reserved MMU window `262,144 B`；
- mismatch/failure markers 为 0。

### Unified guest sustained stress

同一 UIFlow2 soak 镜像在三个独立 artifact-bound lease 中运行 120 秒：

- QOM PSRAM device `8,388,608 B`；
- 普通 DRAM1 heap `4,194,304 B`；
- 每轮分配 `1 MiB` bytearray；
- 读回 sweep 为 `35/35/35`，累计 `105 MiB`；
- active BLE、HLI `45/45`、WiFi、公网 DNS/HTTP、frame、QOM、pcap、
  evidence、bounded TCG 和 cleanup 均 PASS；
- firmware、ELF、QEMU 和工具哈希在运行前后不变。

### Core2 设备组回归

默认 memory/MMU 改动后，定向运行全部 6 个 Core2 case：

- `core2-peripherals`
- `core2-audio`
- `core2-mic`
- `core2-power-monitor`
- `core2-imu`
- `core2-axp192`

结果为 `6/6 PASS`、`24/24` checks，均为一次通过且 `retry_used=false`。

### 契约与文档

- 平台 unittest：`438/438 PASS`；
- docs consistency：`28/28 PASS`；
- runtime coverage、peripheral catalog、QEMU profiles、project snapshot：
  PASS；
- Node upload/SHA 测试：`2/2 PASS`；
- targeted Ruff、compileall、OpenAPI YAML、`git diff --check`：PASS；
- QEMU patch reverse-check：PASS；
- GitHub Actions：`40158433463` PASS。

## 文档整理

当前入口已统一为 8 MiB 模型、普通 4 MiB heap 和 upper-bank MMU remap：

- 根 README、工程交接、项目状态、Backlog、工作流和代码地图；
- Core2 native-HCI 专题、QEMU 适配矩阵和用户固件矩阵；
- Device Service API/OpenAPI、FirmwareManifest；
- catalog source、QEMU profile、设备生成 README/JSON；
- UIFlow2 测试总索引和各 Core2 case README；
- validation ledger 和自动项目快照。

docs consistency 测试新增了旧口径防回退检查：

- 当前 Core2 页面不得再出现 `4 MiB QOM-effective`；
- 不得再把旧 `35/35/36`、`106 MiB` 当作当前 sustained 结果；
- 设备生成页、UIFlow2 索引、catalog/profile 和当前 evidence 必须同时出现
  8 MiB/MMU 事实；
- 旧 evidence 的 runner hash 作为历史固定值验证，最新 evidence 必须绑定
  当前 runner hash。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | `PASS` | patched QEMU 成功重建，SHA256 `80d3c50d...ee8881` |
| transport | `PASS` | Device Service `/api/v1`、QEMU、UIFlow2 和串口/evidence 路径 |
| device_response | `PASS` | 6 个 Core2 外设 case、24 checks |
| data_behavior | `PASS` | upper-bank remap 3/3、105 MiB 全缓冲读回 |
| visual_or_physical | `PASS` | 320x240 frame 与 Core2 UI marker；仅虚拟显示 |
| platform_contract | `PASS` | 438 tests、28 docs tests、Node 2/2、CI |
| physical_hardware | `NOT RUN` | 未使用物理 Core2 |

## 风险与回滚

- 这不是物理 PSRAM、cache timing、带宽或功耗测量；
- MMU model 覆盖已验证的 `esp_himem` 和当前 UIFlow2 路径，不代表所有
  cache/PSRAM controller timing；
- bit-exact BT controller/baseband 和 RF 仍为独立缺口；
- 回滚为 revert
  [`feb42b6`](https://github.com/m5agent/m5stack-esp-emulator/commit/feb42b6e0ddcd35ab4dcd6dfc297111861cfcd14)；
  回滚后 Core2 QOM 和 Device Service 有效内存返回 4 MiB。
