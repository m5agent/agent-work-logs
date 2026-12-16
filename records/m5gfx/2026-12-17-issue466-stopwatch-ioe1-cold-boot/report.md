# M5GFX Issue #466（M5StopWatch 冷启动黑屏）报告

## 背景

- 来源：https://github.com/m5stack/M5GFX/issues/466，作者 `patrickaes`，英文，OPEN，复核前 0 条评论。
- 现象：M5Stack StopWatch（C152）在按钮冷启动（`esp_reset_reason() == 1`）且 `setup()` 首句调用
  `M5.begin()` 时，屏幕全黑；USB 复位后正常。`M5.getBoard()` / `M5.Display.getBoard()` 均为 30，
  `M5.Display.getPanel()` 非空，`468×468`，`M5.Display.init()` 返回 true。`M5.begin()` 前加约
  180 ms 以上延迟即正常。
- 报告者假设：上电后 M5IOE1（0x4F）约 680 ms 才首次 ACK；`stopwatch_power_on` 仅等待 500 ms，
  超时后 M5IOE1 的 G4/G5/G8 与复位脉冲写入全部失败，面板未上电；已识别板型导致后续 `init()` 提前返回，
  无法恢复。
- 目标：按证据优先级复核该因果链，给出是否成立的结论与证据等级。

## 结论

- 状态：`PARTIAL`（源码链路与 host 测试成立；虚拟设备只验证正常上电路径；实机冷启动时序 `NOT RUN`）。
- 关键判断：
  1. `stopwatch_power_on` 在 M5GFX 0.3.1 与 develop（`fcb8c97`）内容一致：
     `ops::i2c_wait_ready(1, 500, 1)`（`src/board_detect/m5/pmic_ops.hpp:100`），后续是对 M5IOE1 的
     Reg 0x23/0x13/0x03/0x05/0x14/0x04/0x06 写序列与 10/8/2 ms 复位脉冲（`:101-108`）。
  2. `run_ops()` 对 `i2c_wait_ready` 使用相对 500 ms deadline；到 deadline 时返回
     `op_status_t::timeout`（`src/board_detect/ops.inl:93-126`）。
  3. 超时后，`prepare()` 以 `retain_confirmed_board=true` 调用 `prepare_power()`
     （`src/board_detect/prepare.inl:831-837`）；后者只有在板型已确认时才保留，设置
     `prepared_power_failed` 并打 `ESP_LOGW("board_detect", "power_on stopped after board confirmation: ...")`
     （`:262-275`），然后继续构造/采用板型。也就是说报告者建议的“至少输出警告”已存在，但不会阻止
     面板在未上电状态下继续初始化。
  4. `M5GFX::init_impl()` 在 `getBoard() != board_t::board_unknown` 时提前返回（0.3.1 `M5GFX.cpp:899`，
     develop `:908`）；`M5GFX.h` 公开接口只有 `setDetectConfig`、`getCandidateBoard`、`getFixedBoard`
     与 `init` 重载，未发现可重跑 `stopwatch_power_on` 或清除已识别板型的公开 API。
  5. host 测试 `test_pm1_member_boot_wait()` 对 StopWatch/PaperMono 序列明确断言：
     `ready_at` 为 0/230/499 ms 时成功，500/501 ms 时在 op index 5（`i2c_wait_ready`）返回 timeout
     （`test/board_detect/ops_host.cpp:508-527`），与报告者“500 ms 短了约 150–180 ms”一致。
  6. M5Unified 0.3.1 在 StopWatch 板型识别后创建 M5IOE1_Class 对象（`M5Unified.inl:1690-1696`），
     并在后续板型初始化里设置 G4 / G3 / G10（`:2041-2056`），与报告者“冷启动后只有 G3/G4 被设置”
     及“G5/G8 未被配置”的寄存器 dump 方向一致；具体位值仍以报告者实机 dump 为准。

## 证据

### 代码或配置

- 源码摘录见 `evidence/source-excerpts.txt`（0.3.1 与 develop 两版行号）。
- 关键位置：
  - `src/board_detect/m5/pmic_ops.hpp:94-109`：StopWatch 上电序列，500 ms 等待。
  - `src/board_detect/ops.inl:93-126`：`i2c_wait_ready` 超时判定。
  - `src/board_detect/prepare.inl:255-275`：超时后保留已确认板型并记录警告。
  - `src/M5GFX.h:230-239,302-307`、`src/M5GFX.cpp:895-905`（0.3.1）：公开 API 与提前返回。
  - `test/board_detect/ops_host.cpp:508-527`：500/501 ms 边界的 host 断言。

### 执行

- 环境：macOS arm64；Arduino-ESP32 `3.3.13`、`arduino-cli 1.6.0`；M5GFX/M5Unified `0.3.1`；
  本机 Device Service `stopwatch` profile（`esp32sim`，CO5300 466×466 显示模型，M5PM1/M5IOE1 寄存器模型）。
- 构建命令（最小 sketch 见 `code/min_sketch.ino`）：
  `arduino-cli compile --fqbn "esp32:esp32:esp32s3:FlashSize=16M,PSRAM=opi,PartitionScheme=app3M_fat9M_16MB"`
  产物 `min_sketch.ino.merged.bin` 16 MiB，SHA256 `c781b0e14bd0ecc821bc62ebadbd5b0bb299502ab75ddfdec9ca0866702b989c`。
- 虚拟设备执行（脚本见 `code/run_stopwatch.py`）：会话 `e1baaef2942c4c79ae06dc2a94e7af37`，
  冷启动 `rst:0x1 (POWERON)`，串口输出
  `RESET_REASON=1` / `M5_BEGIN_MS=649` / `BOARD=30 DISPLAY_BOARD=30` / `PANEL_NULL=0 W=468 H=468` / `DRAWN`，
  首帧 `evidence/frame-esp32sim-v031.png` 可见 `hello`。详见 `evidence/serial-esp32sim-v031.txt`。
- host 测试：在 M5GFX 0.3.1 与 develop 副本各自执行 `sh test/board_detect/run.sh`，均为
  `C++ test programs: 34 passed`，输出见 `evidence/host-tests-031.txt`、`evidence/host-tests-develop.txt`。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | PASS | Arduino-ESP32 3.3.13 编译 0.3.1 最小 sketch 生成 16 MiB merged image |
| transport | PASS | 虚拟 StopWatch 串口输出板型/尺寸/绘制完成标记 |
| device_response | PASS | `BOARD=30`、`PANEL_NULL=0`、`W=468 H=468` |
| data_behavior | PASS | host 测试断言 500 ms 前 ACK 成功、500/501 ms 超时失败 |
| visual_or_physical | PARTIAL | 虚拟设备正常上电路径渲染 `hello`；冷启动延迟黑屏未在虚拟设备或实机复现 |
| 实机冷启动时序 | NOT RUN | 本机无 StopWatch 实机；引用报告者硬件数据 |

## 验证边界

- **未使用虚拟机验证超时路径的原因**：本机 `stopwatch` profile 存在且已实际构建并运行了 0.3.1 最小 sketch，
  但该 `esp32sim` 的 M5IOE1 模型在上电后立即 ACK，不建模冷启动就绪延迟，因此无法触发
  `i2c_wait_ready(1, 500, 1)` 超时；这不是缺 profile 或构建链。
- 报告者的实机观测（首次 ACK 约 680 ms、180 ms 阈值、寄存器 dump `9C/9D` 与 `0C/0C`）
  仅作为引用，本记录不把它们当作本机验证结果。
- 建议修复（把 500 ms 提高到 1500–2000 ms、超时后失败/重试而非静默采用）未实现、未验证。

## 风险与回滚

未修改任何上游仓库、未 push 代码、未关闭 issue，仅做只读分析与虚拟设备运行，无需回滚。
