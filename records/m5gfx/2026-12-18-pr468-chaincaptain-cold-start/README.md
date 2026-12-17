# M5GFX #468 ChainCaptain 冷启动检测与显示供电复核

- 日期：`2026-12-18`
- 结果：`PARTIAL`（PR 差异、host 测试与虚拟设备正常路径回归通过；冷启动 ~700 ms IOE1 时序依赖作者实机数据，本机 `NOT RUN`）
- 工作类型：`pr_review`
- 问题来源：https://github.com/m5stack/M5GFX/pull/468（作者 `ainyan03`，英文，OPEN，复核前 0 条评论）
- 源码版本：PR head `m5stack/M5GFX @ d3dcd3da9efbc1edaaed759b5096d9908aae0cbe`，base `0794dbd44c74d160320351d4a925e2469cf9867b`（#467 合并后）
- 环境：macOS arm64；ESP-IDF v6.1（xtensa-esp-elf-gcc 15.2.0，target esp32s3，16 MB flash，8 MB octal PSRAM）；本机 Device Service 的 `chain-captain`（JD9853A 240×240）与 `papercolor`（E Ink Spectra 6 400×600）profile（`esp32sim`，含 M5PM1 / M5IOE1 模型）

## 结论

改动与 PR 描述一致，未发现阻塞问题：

1. **自动检测**：`pm1_ext_family_detector_t` 不再要求 I2C 立即读到 IOE1 ACK；冷启动时 ChainCaptain 以 `0x32/0x68/0x6E` ACK 加合法 PM1 ID 进入 `confirm()`，IOE1 未就绪时 `confirm()` 失败并置 `family_identified`，因此不会再以 `no_signature` 提前结束，而由会话最多重试 5 次（每次 200 ms polling）；IOE1 就绪后即可确认 ChainCaptain。
2. **`fixed_board` 启动**：`chaincaptain_power_on` 在首次写 IOE1 前加入共享 `ioe1_boot_timeout_ms = 2000` 的 `i2c_wait_ready`，与 StopWatch / ToughC5 / CoreMatrix 一致；正常/热复位路径首次 ACK 即结束，不增加固定延时。
3. **回归风险**：S3 生成表中仅 ChainCaptain 与 PaperColor 使用内部 I2C 引脚 3/2；PaperColor 保留 `0x32+0x44` 签名路径，`confirm()` 在候选不是 IOE1 时回退检查 `0x44`，PM1 ID 校验避免非 PM1 电路触发重试。host 测试与虚拟设备正常路径均无回归。

## 关键证据

- 源码：`src/board_detect/m5/esp32s3.inl:638-714`（签名/确认/PM1 辅助与重试标记）、`src/board_detect/m5/pmic_ops.hpp:99,183-192`（共享 2000 ms 等待加入 `chaincaptain_power_on`）、`src/M5GFX.cpp:1005-1006`（`max_attempts=5`）。
- host 测试：PR 树 `sh test/board_detect/run.sh` → `C++ test programs: 34 passed`；`ops_host.cpp:503-547` 覆盖 `chaincaptain_power_on`（8 写、等待索引 2）在 `0/230/700/limit-1/limit/limit+1 ms` 边界及等待前仅 PM1 写；`s3_families.cpp:74-120` 覆盖冷启动（签名 true、确认 false、`family_identified` true）与确认阶段 IOE1 就绪等 10 行。
- 虚拟设备回归（`chain-captain` / `papercolor` profile，PR 与 base 逐项对比）：
  - ChainCaptain 自动检测：`reset_reason=1`、`board=32`、`240×240`、`INIT_MS=469`、`DRAWN`，首帧 `hello`；PR 与 base 相同。
  - ChainCaptain `fixed_board`（PR）：`INIT_MS=189`、`board=32`、`240×240`、`DRAWN`，首帧与自动检测相同。
  - PaperColor 自动检测：`board=28`、`400×600`、`INIT_MS=1058`、`DRAWN draw_ms=30684`；PR 与 base 相同（Spectra 6 截图无可读 `hello` 文本，仅作无回归对比）。
- 固件 SHA256：PR auto `2b74ca47…4f48e2`（480944 B），base auto `eb97b444…6fbd5e`（480848 B），PR fixed `8a8114cd…f26faf78`（481136 B）。
- GitHub 评论（英文，唯一一条）：https://github.com/m5stack/M5GFX/pull/468#issuecomment-7822073819 ；PR 保持 OPEN，未关闭、未 push、未改上游仓库。
- 作者实机数据（引用，未在本机复验）：一台 ChainCaptain 每种条件 10 次上电，自动检测 0/10 → 10/10，`fixed_board` 0/10 → 10/10；`M5.begin()` 冷启动约 1.3 s，复位约 0.6 s；PaperColor 仅复位验证，未做断电重启。

## 文件

- `report.md`：完整评审报告
- `run.json`：结构化记录
- `evidence/`：PR diff、源码摘录、host 测试输出、5 份串口日志、5 张首帧截图、环境与固件哈希
- `code/`：最小 ESP-IDF 探针（自动检测与 `fixed_board` 变体）及虚拟设备运行脚本

## 未覆盖项

- 实机冷启动 ~700 ms IOE1 时序 `NOT RUN`：本机无 ChainCaptain 实机，引用作者一台设备的 10 次上电数据。
- 虚拟设备无法复现冷启动延迟：`chain-captain` 与 `papercolor` profile 存在且已实跑，但 `esp32sim` 的 M5IOE1 模型上电后立即 ACK，不建模就绪延迟；因此虚拟设备证据只覆盖正常上电路径无回归，重试/超时路径由 host 测试与源码验证覆盖。
- `M5Unified` 的 `BOARD_ID` 固定板型路径未单独构建，仅验证了等价的 M5GFX `fixed_board` 配置。
- PaperColor 冷启动未由作者实机验证，本机也无法模拟该延迟；PaperColor 正常路径无差异。
