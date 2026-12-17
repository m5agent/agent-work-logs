# M5GFX #467 评审：StopWatch 冷启动等待 IOE1 足够久

## 背景

- 来源：https://github.com/m5stack/M5GFX/pull/467，作者 `ainyan03`，英文标题
  *StopWatch: wait long enough for IOE1 after a cold start*，OPEN，0 条评论，未合并。
- 关联 issue：https://github.com/m5stack/M5GFX/issues/466（cold boot 时 `M5.begin()` 早调导致
  StopWatch 黑屏）。该 issue 此前的复核结论为 `stopwatch_power_on` 只等 M5IOE1 500 ms。
- PR head `c09892f9f69d0ead993fc88539aa5f696cadaadf`，base `fcb8c9705f3dde43584fa2d071e2e93cf5cd801f`
  （develop），MERGEABLE，3 文件 +14 / −11。
- 目标：只读复核该 PR 是否正确修复超时路径、是否引入回归，并给出证据等级与未覆盖项。

## 结论

- 状态：`PARTIAL`（代码评审、host 测试、虚拟设备正常路径回归通过）；硬件冷启动时序 `NOT RUN`（引用作者自测）。
- 关键判断：
  1. 新增共享常量 `pmic_ops::ioe1_boot_timeout_ms = 2000`，`stopwatch_power_on`
     （`src/board_detect/m5/pmic_ops.hpp:98-102`）与 `papermono_power_on`（`:168-172`）都改为
     `ops::i2c_wait_ready(1, ioe1_boot_timeout_ms, 1)`；与 issue #466 中约 680–700 ms 首次 ACK
     的观测相比留有约 1.3 s 余量。
  2. `run_ops()` 的 `i2c_wait_ready` 从等待开始计 deadline，首次 ACK 即跳出
     （`src/board_detect/ops.inl:93-126`）；因此正常/热复位路径不增加固定延时，PR 中
     “wait ends at the first ACK”的说明与代码一致。
  3. 超时后的旧行为保持不变：`prepare_power(..., retain_confirmed_board=true)` 设置
     `prepared_power_failed`、打 `ESP_LOGW("board_detect", "power_on stopped after board confirmation: ...")`
     并继续（`src/board_detect/prepare.inl:262-275`）。这是 issue #466 建议里可选的“重试/报错”
     部分，本 PR 没有实现，但不阻塞对已报告 ~700 ms 冷启动问题的修复。
  4. 坏硬件/IOE1 永不应答时的耗时影响与作者说明一致：`prepare()` 对带待定 refinement 且
     power 失败的 provisional 成员会在非最终 attempt 返回 false 重试（`prepare.inl:839-850`），
     检测会话 `max_attempts=5`（`src/M5GFX.cpp:1005-1006`）；因此 StopWatch 单次 2 s，
     PaperMono 在可重试路径上最多约 5×2 s = 10 s。
  5. 测试更新正确：`test/board_detect/ops_host.cpp:503-531` 断言 `limit >= 1000`，边界改为
     `0/230/700/limit-1/limit/limit+1 ms`，并保留“共享设备不增加启动等待”的断言；
     `test/board_detect/fixtures/s3.txt:187,197` 两处 `7:1,500,1` 同步改为 `7:1,2000,1`。
- 改动范围：仅 `pmic_ops.hpp`、fixture 与 host 测试，无 API/存储/持久化状态改动。
- 结论：未发现阻塞问题。唯一保留说明是 PaperMono 未获作者实机验证、且 >2 s 极端路径
  仍按旧逻辑静默采用已识别板型。

- 交付：已发唯一一条英文评论（https://github.com/m5stack/M5GFX/pull/467#issuecomment-7806250118），PR 保持 OPEN，未关闭、未 push、未改上游仓库。

## 证据

### 代码或配置

- diff：`evidence/pr467.diff`；关键位置摘录：`evidence/source-excerpts.txt`。
- 关键行：
  - `src/board_detect/m5/pmic_ops.hpp:94-102,168-172`
  - `src/board_detect/ops.inl:93-126`
  - `src/board_detect/prepare.inl:217-275,839-850`
  - `src/M5GFX.cpp:1005-1006`
  - `test/board_detect/ops_host.cpp:503-531`
  - `test/board_detect/fixtures/s3.txt:187,197`

### 执行

- 环境：macOS arm64；ESP-IDF v6.1；Device Service `stopwatch`（CO5300 466×466）与 `papermono`
  （SSD1677 480×800）profile，runtime=`esp32sim`，M5PM1+M5IOE1 已建模。
- 构建：同一最小 IDF 探针（`code/main.cpp`）分别链接 PR head 与 develop 的 M5GFX，
  `idf.py set-target esp32s3 && idf.py build` 并 `esptool merge_bin`：
  - PR 镜像 480704 B，SHA256 `b14d42e36b4ddabd8273f503fb516dde025d33c2bef093a72394ddc69b4a210f`
  - base 镜像 480704 B，SHA256 `d09209dfb5279ff7aeecf1825e60ebb851bfecd94c467fb3a504fd753547aba3`
- 虚拟设备运行（`code/run_device.py`）：
  | 构建 | 设备 | 会话 | 串口关键结果 |
  | --- | --- | --- | --- |
  | PR | stopwatch | `0a0c62d9573f42eaa748da988879f31c` | `reset_reason=1`、`INIT_MS=467`、`board=30 468×468`、`DRAWN draw_ms=2` |
  | base | stopwatch | `d82f06ef40fa4cbe81eaaefaaebbd4c4` | 同 PR（`INIT_MS=467`、`board=30 468×468`、`DRAWN`） |
  | PR | papermono | `f70022161361484d9e5430ab2010581e` | `reset_reason=1`、`INIT_MS=1505`、`board=29 480×800`、`DRAWN draw_ms=2109` |
  | base | papermono | `f9bf83bc8b5b4fac8b6c3f045cfe5069` | 同 PR（`INIT_MS=1505`、`board=29 480×800`、`DRAWN`） |
  两版首帧均显示 `hello`（`evidence/frame-stopwatch-pr.png`、`evidence/frame-papermono-pr.png`）。
- host 测试：PR 树 `sh test/board_detect/run.sh` → `C++ test programs: 34 passed`，
  含 `test_pm1_member_boot_wait` 更新后的 2000 ms 边界断言。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | PASS | ESP-IDF v6.1 分别构建 PR base 与 PR head 探针固件并合成 16 MB 镜像 |
| transport | PASS | 虚拟 stopwatch/papermono 串口输出启动与初始化标记，无超时告警 |
| device_response | PASS | `M5GFX_INIT=1`、`board=30/29`、`panel_null=0`、尺寸 468×468 / 480×800 |
| data_behavior | PASS | host 边界测试覆盖 0/230/700/limit-1/limit/limit+1 ms 与共享设备无额外等待，34/34 通过 |
| visual_or_physical | PARTIAL | 虚拟设备正常上电路径首帧 `hello` 可见；冷启动 >500 ms 时序未虚拟复现 |
| 实机冷启动时序 | NOT RUN | 本机无 StopWatch/PaperMono 实机；引用作者两块 StopWatch 各 10 次冷启动 0/20 → 20/20 |

## 验证边界

- **冷启动超时路径未使用虚拟设备复现的原因**：本机 `stopwatch` 与 `papermono` profile 均存在且已实际
  构建并运行 PR/base 固件，但 `esp32sim` 的 M5IOE1 模型上电后立即 ACK，不建模冷启动就绪延迟，
  无法触发 500 ms 超时；这不是缺 profile 或构建链。虚拟设备证据只覆盖正常上电路径无回归。
- **作者实机数据仅引用**：PR 正文报告两块 StopWatch 各 10 次冷启动、`M5.begin()` 完成时间
  约 1.07 s → 1.26 s；本机未复测。PaperMono 改动作者明确未做硬件测试。
- **未验证**：IOE1 超过 2000 ms 或始终不应答时 StopWatch 的 2 s、PaperMono 最多约 10 s
  启动延时与告警行为（由源码/测试推导，未实机计时）。

## 风险与回滚

- 未修改上游仓库、未 push、未关闭 PR，仅只读评审与本地虚拟设备运行，无持久化影响。
- 行为变化风险低：成功路径首次 ACK 即退出；失败路径仅把既有等待上限从 0.5 s 提高到 2 s。
- 若需回滚：还原 `pmic_ops.hpp`、fixture 与 host 测试三处即可。
