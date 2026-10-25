# Core2 8 MiB PSRAM、upper-bank MMU 与当前文档收敛

- 日期：`2026-10-25`
- 结果：`PASS`（virtual-device validation）
- 工作类型：`code_change`
- 问题来源：用户要求完整整理当前代码和文档，并核对模拟器与真实 Core2 8 MiB PSRAM 的差异
- 源码版本：[`m5stack-esp-emulator @ feb42b6`](https://github.com/m5agent/m5stack-esp-emulator/commit/feb42b6e0ddcd35ab4dcd6dfc297111861cfcd14)
- 基线：[`8ac85a4`](https://github.com/m5agent/m5stack-esp-emulator/commit/8ac85a474e8ad52eb3b4f5836e4344b6e1883c5c)
- 环境：macOS Apple Silicon；patched QEMU `qemu-system-xtensa`；Device Service `/api/v1`

## 结论

`m5core2` machine 的默认/QOM PSRAM 已从 4 MiB 提升为 8 MiB，并模型化
DRAM1 的 128 个 32 KiB MMU 页。普通 ESP32 DRAM1 heap 仍保持架构允许的
4 MiB 直接映射窗口；upper 4 MiB 通过 `esp_himem` 和 MMU alias remap
验证。

三个独立 lease 的 upper-bank bank-switch probe、三个独立 120 秒 sustained
stress lease、Core2 6 个设备 case/24 个外设检查、438 项平台测试和 CI 均
通过。旧 4 MiB“当前状态”已从 README、设备生成页、catalog/profile、API、
Backlog 和测试索引收敛；旧值只在带日期的历史 evidence 中保留。

## 关键证据

- QEMU SHA256：`80d3c50d1cc1d24a9686492bcb064891d43b7058c4e829ba2dc5879fbfee8881`
- upper-bank probe：`3/3 PASS`；每轮 QOM `8,388,608 B`、himem
  `4,456,448 B`、MMU reserve `262,144 B`
- unified guest stress：`3/3 PASS`；普通 4 MiB heap 上各完成 35 次
  1 MiB 全缓冲校验，累计 `105 MiB`
- Core2 device group：`6/6 PASS`、`24/24` checks、无 retry
- 平台测试：`438/438 PASS`
- Docs consistency：`28/28 PASS`
- GitHub Actions：[CI 40158433463](https://github.com/m5agent/m5stack-esp-emulator/actions/runs/40158433463) PASS

## 文件

- `report.md`：实现、验证、边界和回滚
- `run.json`：结构化记录
- `evidence/verification-summary.txt`：测试与工具结果摘要
- `evidence/core2-himem-bank-switch-3x.json`：upper-bank MMU probe
- `evidence/core2-psram-sustained-8m-3x120.json`：unified guest 持续压力
- `evidence/core2-psram-device-group.json`：设备组回归
- `patches/0001-core2-eight-mib-psram.patch`：QEMU 模型 patch

## 未覆盖项

- 物理板载 PSRAM 的容量、cache/PSRAM timing、带宽和性能未测量；
- bit-exact Espressif BT controller/baseband、RF/PHY 和电气行为未验证；
- 物理硬件验证为 `NOT RUN`；
- 长时并发、吞吐和其他 teardown 模式仍由 `CORE2-02` 跟踪。
