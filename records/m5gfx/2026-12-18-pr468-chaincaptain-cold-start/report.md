# M5GFX #468 评审：ChainCaptain 冷启动板型检测与显示供电

## 背景

- 来源：https://github.com/m5stack/M5GFX/pull/468，作者 `ainyan03`，英文标题
  *ChainCaptain: detect the board and power the display after a cold start*，OPEN，0 条评论，MERGEABLE。
- 关联：延续 #467 / issue #466 的 M5IOE1 冷启动延迟问题。作者报告 ChainCaptain 上电后
  IOE1 约 700 ms 后才在 I2C 应答；修改前 `M5.begin()` 在 `setup()` 顶部调用时被识别为
  StampS3 且显示不亮。
- PR head `d3dcd3da9efbc1edaaed759b5096d9908aae0cbe`，base `0794dbd44c74d160320351d4a925e2469cf9867b`
  （#467 合并后），4 文件。
- 目标：只读复核自动检测重试路径与 `fixed_board` 供电等待是否正确修复冷启动问题、是否引入回归，
  并给出证据等级与未覆盖项。

## 结论

- 状态：`PARTIAL`（代码评审、host 测试、虚拟设备正常路径回归通过）；物理冷启动时序 `NOT RUN`
  （引用作者实机数据）。
- 未发现阻塞问题。关键判断：
  1. **自动检测重试**：`src/board_detect/m5/esp32s3.inl:644-672` 将 ChainCaptain 签名改为
     `0x32/0x68/0x6E` ACK 加独立检查 `0x4F` IOE1 ACK；IOE1 未 ACK 时若 `0x32+0x44`
     （PaperColor）不匹配且 `pm1_present(ctx, 20)` 读到 PM1 ID，则返回 `candidate_t::chaincaptain`
     并让 `signature()` 为 true。冷启动（IOE1 未就绪）时进入 `confirm()`，因 `confirm_attempted=true`
     不会落到 `no_signature`（`src/board_detect/detection_integration.inl:102`），
     会话按 `max_attempts=5` 重试（`src/M5GFX.cpp:1005-1006`）。
  2. **确认阶段轮询**：`confirm()`（`esp32s3.inl:674-703`）先校验 PM1 ID（200 ms polling），
     候选为 ChainCaptain 时读取 IOE1（200 ms polling，首次成功即返回）；未就绪且 `0x44` 不应答时，
     置 `ctx.family_identified = true` 并返回 false，阻止后续 AirQ/DualKey 等家族在本次尝试中探测
     这些共享引脚；下一轮重试重新探测。按作者 ~700 ms 首次 ACK，5 次 × 200 ms 的窗口可覆盖，
     与其测得 `M5.begin()` 约 1.3 s 完成一致。
  3. **`fixed_board` 供电等待**：`src/board_detect/m5/pmic_ops.hpp:183-192` 在
     `chaincaptain_power_on` 的两条 PM1 写之后、首次 IOE1 写之前加入
     `i2c_wait_ready(1, ioe1_boot_timeout_ms, 1)`，复用 #467 的 2000 ms 常量，与 StopWatch /
     ToughC5 / CoreMatrix 一致；`ops.inl` 的等待在首次 ACK 即结束，热复位正常路径无固定延时。
  4. **影响面**：S3 生成板卡表中仅 ChainCaptain 与 PaperColor 使用内部 I2C 引脚 3/2
     （`src/board_detect/m5/generated/esp32s3_board_data.hpp:364-398`）。PaperColor 保留
     `0x32+0x44` 签名分支；当候选不是 IOE1 时 `confirm()` 回退检查 `0x44` 并指派 PaperColor
     （`esp32s3.inl:693-701`）。非 PM1 的 `0x32/0x68/0x6E` 组合不会进入重试。
  5. **测试更新**：`test/board_detect/ops_host.cpp:511-547` 将 `chaincaptain_power_on`
     （8 次写，等待索引 2，等待前 2 次 PM1 写）加入 0/230/700/limit-1/limit/limit+1 ms 边界表，
     并把“无 IOE1 的设备不等待”用例改为 `pm1_devices` + `sticks3_power_on`；
     `test/board_detect/s3_families.cpp:74-120` 新增 `pm1_ext_table` 10 行，覆盖冷启动重试标记、
     确认阶段 IOE1 就绪、PaperColor 兼容地址等。

- 交付：已发唯一一条英文评论（https://github.com/m5stack/M5GFX/pull/468#issuecomment-7822073819），PR 保持 OPEN，未关闭、未 push、未改上游仓库。

## 证据

### 代码与配置

- diff：`evidence/pr468.diff`；关键位置摘录：`evidence/source-excerpts.txt`。
- 关键行：
  - `src/board_detect/m5/esp32s3.inl:638-714`
  - `src/board_detect/m5/pmic_ops.hpp:96-100,183-192`
  - `src/board_detect/detection_integration.inl:100-104`
  - `src/M5GFX.cpp:1003-1007`
  - `test/board_detect/ops_host.cpp:503-547`
  - `test/board_detect/s3_families.cpp:74-120`

### 执行

- 环境：macOS arm64；ESP-IDF v6.1（xtensa-esp-elf-gcc 15.2.0）；Device Service
  `chain-captain`（JD9853A 240×240）与 `papercolor`（E Ink Spectra 6 400×600）profile，
  runtime=`esp32sim`。
- 构建：同一最小 IDF 探针（`code/main.cpp`）分别链接 PR head 与 base 的 M5GFX，
  `idf.py set-target esp32s3 && idf.py build` 并 `esptool merge-bin` 合成 16 MB 镜像；
  PR `fixed_board` 变体通过 `PROBE_FIXED_BOARD=1` 设置 `lgfx::board_M5ChainCaptain`：
  - PR auto：480944 B，SHA256 `2b74ca4779fa2802eb5fb650965468673d852d2fbef0eac537baf3e0db4f48e2`
  - base auto：480848 B，SHA256 `eb97b444dd7877bb7311b0b2b0b870ad46fd8a480d71f8eb018ac3ce20f6bd5e`
  - PR fixed：481136 B，SHA256 `8a8114cd2157f83923873d76d02dd44d47152a9de1d3b65dbb63e234f26faf78`
- 虚拟设备运行（`code/run_device.py`）：
  | 构建 | 设备 | 会话 | 串口关键结果 |
  | --- | --- | --- | --- |
  | PR auto | chain-captain | `58650977a6194a18b912dcc0af27d932` | `reset_reason=1`、`board=32`、`240×240`、`INIT_MS=469`、`DRAWN draw_ms=0` |
  | base auto | chain-captain | `9e9815c9c2d8428cb4b3f6c175eff6aa` | 与 PR 相同 |
  | PR fixed | chain-captain | `7275fcc56b3b4b53889944dd6be2bd1f` | `fixed_board=1`、`board=32`、`240×240`、`INIT_MS=189`、`DRAWN` |
  | PR auto | papercolor | `2a2ea553af084df9bd39fed43d114594` | `board=28`、`400×600`、`INIT_MS=1058`、`DRAWN draw_ms=30684` |
  | base auto | papercolor | `637625e476a54f23a040f27d08edc767` | 与 PR 相同 |
  ChainCaptain 三个会话首帧均显示 `hello`（sha256 `7fee6176…`）；PaperColor PR 与 base 截图
  sha256 相同（`a0004461…`），但 Spectra 6 截图无清晰可读文本，只作为无回归对比。
- host 测试：PR 树 `sh test/board_detect/run.sh` → `C++ test programs: 34 passed`
  （`evidence/host-tests-pr.txt`）。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | PASS | ESP-IDF v6.1 构建 PR/base 自动检测与 PR fixed_board 固件并合成镜像 |
| transport | PASS | 虚拟 chain-captain / papercolor 串口输出启动、检测、初始化与绘制标记 |
| device_response | PASS | `M5GFX_INIT=1`、`board=32/28`、`panel_null=0`、尺寸 240×240 / 400×600 |
| data_behavior | PASS | host 34/34，覆盖 ChainCaptain 等待序列边界、冷启动签名/确认与 `family_identified` |
| visual_or_physical | PARTIAL | ChainCaptain 虚拟首帧 `hello` 可见；PaperColor 截图仅确认与 base 相同；~700 ms 冷启动时序未虚拟复现 |
| 实机冷启动时序 | NOT RUN | 本机无 ChainCaptain 实机；引用作者一台设备每种条件 10 次上电数据 |

## 验证边界

- **冷启动延迟未使用虚拟设备复现的原因**：`chain-captain` 与 `papercolor` profile 均存在且已实际
  构建并运行 PR/base 固件，但 `esp32sim` 的 M5IOE1 模型上电后立即 ACK，不建模冷启动就绪延迟，
  无法触发自动检测重试等待或 `fixed_board` 的 2000 ms 等待超时；这不是缺 profile 或构建链。
  虚拟设备证据只覆盖正常上电路径无回归。
- **作者实机数据仅引用**：一台 ChainCaptain 10 次上电，自动检测 0/10 → 10/10、`fixed_board`
  0/10 → 10/10，`M5.begin()` 冷启动约 1.3 s、复位约 0.6 s；PaperColor 仅复位验证，未断电重启。
  本机未复测。
- **未验证**：IOE1 超过重试窗口或超过 2000 ms 仍不应答时的失败表现与耗时；`M5Unified`
  `BOARD_ID` 固定板型路径（仅测等价 M5GFX `fixed_board`）；PaperColor 冷启动实机行为。

## 风险与回滚

- 未修改上游仓库、未 push、未关闭 PR，仅只读评审与本地虚拟设备运行，无持久化影响。
- 行为变化风险低：正常/热复位路径首次 ACK 即通过；新增 PM1 ID 读取只在
  `0x32/0x68/0x6E` 全 ACK 且 IOE1 与 `0x44` 均未 ACK 时发生，且受 20 ms polling 限制。
- 若需回滚：还原 `esp32s3.inl`、`pmic_ops.hpp`、`ops_host.cpp`、`s3_families.cpp` 四处即可。
