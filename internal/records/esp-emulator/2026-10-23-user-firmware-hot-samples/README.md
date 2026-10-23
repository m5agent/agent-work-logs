# ESP-Emulator 热门用户固件批量烧录与模拟器修复

- 日期：`2026-10-23`
- 结果：`PARTIAL`
- 工作类型：`code_change`
- 问题来源：用户要求每个设备选取 3 个热门 M5Burner 用户固件，在模拟器烧录并测试，记录错误并修复
- 源码版本：`m5agent/m5stack-esp-emulator @ 22836687aa30f5fc170669fbfaeb95cf26b6b5af`
- 合并前远端基线：`48960468a297a47f66584a363f21df1b7a20d0cc`
- QEMU 基线：ESP32-S3 `da100c909249926b9f4458f18e4f2d216d08f51a`；ESP32-C6 `febae182e132e4055529be423a818225ebddaa3a`
- 环境：macOS Apple Silicon；Device Service `/api/v1`；QEMU 9.2.2；无真机

## 结论

13 个可按 M5Burner ESP 固件烧录的设备共选出 38 个兼容热门样本：24 `PASS`、
10 `PARTIAL`、4 `FAIL`。StamPLC 仅找到 2 个兼容的非基线样本；
CardputerZero 是 ARM64 Linux 设备，M5Burner 中没有 CardputerZero ESP 固件，
未用不兼容样本凑数。

模拟器侧修复覆盖 M5Burner CDN 回退、P4 bootloader 定位、Core2/Tab5 exact
host-image、Tab5 板载 I2C、Core2 服务 PSRAM、S3 LEDC/cache/APPCPU/SPI panel、
C6 I2C/LEDC/PCR/SPI2/GDMA 等路径。修复后 Cardputer ADV、CoreS3、PaperColor、
PaperMono、StackChan、StickS3、StopWatch 的 3/3 样本均 `PASS`；AtomS3R 为
2 `PASS` + 1 `PARTIAL`。

最新 67-case UIFlow2 回归为 65 `PASS` / 2 `FAIL`。两个失败都停在 Core2
banner，单跑 `core2-audio` 和 `core2-power-monitor` 均为 `PASS`，说明仍是
已知 Core2 启动缓存/时序抖动，而不是音频或 INA3221 数据面回归。

本记录属于虚拟设备验证，可用于复现外部结论，但不得描述为物理硬件测量；
真实硬件验证仍为 `NOT RUN`。

## 关键证据

- 用户固件矩阵：38 个样本，`PASS=24`、`PARTIAL=10`、`FAIL=4`。
- 平台测试：156/156 `PASS`。
- `runtime_coverage.py --check`：`PASS`。
- `peripheral_catalog.py --check`：`PASS`。
- 全量 UIFlow2 外设矩阵：65/67 `PASS`；两个 Core2 失败单跑均 `PASS`。
- Tab5 小智：板载 I2C 器件接入后从 PI4IOE `ESP_ERR_INVALID_STATE` abort
  推进到 MIPI DSI 初始化，最终仍为 `PARTIAL`。
- Core2 AWS：明确停在缺失 ATECC608 安全元素，`abort()` 可稳定复现。
- NanoC6 Zigbee：`Zigbee_main` Task WDT；C6 model 尚无 IEEE 802.15.4
  controller/radio 数据面。

## 文件

- `report.md`：完整根因、修复、验证矩阵、残留问题和回滚说明
- `run.json`：机器可读执行记录
- `evidence/user-firmware-matrix.summary.json`：38 个用户固件样本摘要
- `evidence/peripheral-matrix-67.summary.json`：67-case 回归摘要
- `evidence/validation.summary.json`：单测、静态检查、patch 验证摘要
- `evidence/*.summary.txt`：关键失败与 Tab5 修复前后串口摘录
- `patches/0001-esp-emulator-user-firmware-matrix.patch`：主仓库、工具和文档
- `patches/0002-qemu-esp32s3-user-firmware-hot-samples.patch`：S3 增量
- `patches/0003-qemu-esp32c6-user-firmware-hot-samples.patch`：C6 增量

## 未覆盖项

- 真机烧录、启动和功能验证：`NOT RUN`
- CardputerZero：无对应 M5Burner ESP 固件，不适用
- StamPLC 第三个非基线热门样本：未找到兼容样本
- 4 个 `FAIL`：NanoC6 Zigbee、Core2 UIFlow、Core2 AWS、Tab5 UserDemo
- 10 个 `PARTIAL`：主要缺完整 UI、文件系统、射频、SD 或应用级闭环
- 用户固件中的 WiFi/BLE/云服务/长时间稳定性：未做等同真机的网络与耐久验证
