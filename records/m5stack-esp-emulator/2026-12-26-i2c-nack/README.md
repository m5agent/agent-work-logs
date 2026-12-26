# CoreS3 与 Tab5 的空地址误检

2026-12-26 · issue · **PARTIAL** · virtual-device validation

[CoreS3 #495](https://github.com/m5agent/m5stack-esp-emulator/issues/495) 和 [Tab5 #490](https://github.com/m5agent/m5stack-esp-emulator/issues/490) 的原版固件均在原生虚拟设备上复现崩溃。保持模拟器和接线不变，只改动 ESP-IDF 的 I²C 主机驱动，空设备误判消失。两款应用尚未取得重建版本。

| 原生 esp32sim b41360ac，空地址 0x08 | 旧驱动误判次数 | 修复后误判次数 |
| --- | ---: | ---: |
| CoreS3 | 50/100 | 0/100 |
| Tab5，Core 0 有短临界区 | 37/100 | 0/100 |
| Tab5，无额外负载 | 0/100 | 0/100 |

带 CardKB 的阳性对照在修复后均读到 `00 41 42`。未测物理设备。

- [复现、修复步骤与验收边界](report.md)
- [可重建的最小固件、运行脚本和双轮结果](code/i2c-probe/README.md)
- [设备服务证据摘要](evidence/native-summary.json) · [固件和检查清单](run.json)
