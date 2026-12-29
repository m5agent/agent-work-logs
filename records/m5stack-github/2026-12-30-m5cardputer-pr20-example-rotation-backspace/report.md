# m5stack/M5Cardputer PR #20 示例旋转与 Backspace 修复评审报告

## 背景

- 来源：https://github.com/m5stack/M5Cardputer/pull/20，作者 `socaseinpoint`，base `master` @ `3723771759bd9f329b12aa5a889cba6d36917683`，head `c25611147f116e058e60fb0cda122d1c73b0c651`。评审时 OPEN、MERGEABLE/CLEAN、无评论无 review。
- 现象：PR 描述指出两点：
  1. M5GFX 0.3.0 将 Cardputer/Cardputer-ADV 的 rotation 0 改为正立方向，示例里原有的 `setRotation(1)` 现在得到竖屏；PR 从 11 个示例删除该调用。
  2. #15 合并后普通 Backspace 置 `status.backspace`，Fn+Backspace 才置 `status.del`；`inputText`、`REPL`、`SSHClient` 仍检查 `status.del`，导致单独按 Backspace 无效；PR 改为 `status.backspace`。`mic_wav_record` 因 `status.del` 用于删除文件而保留。
- 作者同时询问 tag `1.2.0` 的 `library.json`/`library.properties` 仍写 `1.1.1` 是否应在本 PR 修正。
- 目标：只读评审改动正确性、兼容性和版本依赖，给出同语言（英文）单条回复。

## 结论

- 状态：`PARTIAL`（partial verification：virtual-device validation + partial host-level build + code-level verification；physical hardware NOT RUN；主审查任务超时，未全部完成，剩余部分需人工继续）。
- 关键判断：
  - 12 个改动文件全部位于 `examples/`（+4/-15），未改库源码；删除 `setRotation(1)` 在 M5GFX 0.3.x 修复竖屏，在 0.2.x 保持原横屏行为；`status.backspace` 修复与 #15 的键盘字段语义一致；`mic_wav_record` 保留 `status.del` 合理。
  - tag `1.2.0`（`2d4fa6646e4e5b47e0af96214b003aa7b15b8d81`，2026-06-08，合并 #15）内 `library.json` 和 `library.properties` 仍为 `1.1.1`；master 同样为 `1.1.1`；Arduino Library Manager 索引仅列到 `1.1.1`。PR head 的 `inputText` 用 tag `1.1.1` 编译失败（缺少 `backspace` 字段），用 tag `1.2.0` 通过。版本元数据需要发布前修正，是否纳入本 PR 由维护者决定。
- 改动范围：仅 `examples/`：
  - `examples/Advanced/SSHClient/SSHClient.ino`
  - `examples/Basic/button/button.ino`
  - `examples/Basic/buzzer/buzzer.ino`
  - `examples/Basic/ir_nec/ir_nec.ino`
  - `examples/Basic/keyboard/inputText/inputText.ino`
  - `examples/Basic/keyboard/multiPress/multiPress.ino`
  - `examples/Basic/keyboard/singlePress/singlePress.ino`
  - `examples/Basic/keyboard/usbKeyboard/usbKeyboard.ino`
  - `examples/Basic/mic/mic.ino`
  - `examples/Basic/mic_wav_record/mic_wav_record.ino`
  - `examples/Basic/sdcard/sdcard.ino`
  - `examples/UI/REPL/ReplView.cpp`

## 证据

### 代码与配置

- 键盘字段实现（PR head）：
  - `src/utility/Keyboard/Keyboard.cpp:169-170`：Fn 层 `KEY_DELETE` → `status.del = true`。
  - `src/utility/Keyboard/Keyboard.cpp:253-254`：普通 `KEY_BACKSPACE` → `status.backspace = true`。
  - `src/utility/Keyboard/Keyboard.h`：`KeysState` 同时含 `bool backspace` 与 `bool del`。
  - tag `1.1.1` 的 `Keyboard.h` 只有 `bool del`，没有 `backspace`。
- 示例判定点（PR head）：
  - `inputText.ino:53` `if (status.backspace)`
  - `ReplView.cpp:156` `if (status.backspace)`
  - `SSHClient.ino:141`、`:234` `if (status.backspace && ...)`
  - `mic_wav_record.ino:236` `if (status.del)`（执行 `SD.remove(filePath)`）
- M5GFX 旋转事实：
  - `0.2.10`、`0.2.36` 的 `src/M5GFX.cpp`：`board_M5Cardputer` 默认 `r=1`、`w=240`、`h=135`。
  - `0.3.0`/`0.3.2` 的 `src/M5GFX.cpp`：`board_M5Cardputer` 与 `board_M5CardputerADV` 默认 `r=0`，`pnl_cfg.offset_rotation=1`；commit `a1e39fe` 包含于 0.3.0/0.3.1/0.3.2。
- 版本元数据：
  - tag `1.2.0`：`library.json` `"version": "1.1.1"`；`library.properties` `version=1.1.1`。
  - master `3723771`：同上。
  - `arduino-cli lib search M5Cardputer`：`Versions: [1.0.0, 1.0.1, 1.0.2, 1.0.3, 1.1.0, 1.1.1]`。
- 完整扫描记录见 `evidence/code-scan.txt`。

### 执行

- 环境：macOS；`arduino-cli` 1.6.0；board core `m5stack:esp32` 3.3.10-a；FQBN `m5stack:esp32:m5stack_cardputer`；M5Cardputer PR head / `master` / tag `1.1.1` / tag `1.2.0`。
- 库版本组合：
  - M5GFX 0.3.2 + M5Unified 0.3.2（主路径）
  - M5GFX 0.2.36 + M5Unified 0.2.29
  - M5GFX 0.2.10 + M5Unified 0.2.8（满足 M5Unified 0.2.8 对 M5GFX >=0.2.10 的依赖）
- 探针：
  - `code/rotation.ino`：`M5Cardputer.begin(cfg, true)` 后按编译宏选择是否执行 `M5Cardputer.Display.setRotation(1)`，串口打印 board、逻辑宽高与 `getRotation()`，并绘制边框/文字后截帧。
  - `code/backspace.ino`：按编译宏选择 `status.backspace` 或 `status.del` 作为删除条件，串口打印每次键盘事件的 `word`、`backspace`、`del` 与当前文本。
  - 两个 probe 的 merged 镜像均 4,194,304 字节，SHA-256 见 `evidence/probe-binary-sha256.txt`；经本地 esp32sim 虚拟设备服务按 `cardputer` / `cardputer-adv` profile 组合为 8 MiB 固件并启动会话，等待串口标记，读取串口和 `frame.png`，结束后停止会话。
- 虚拟设备输入（Cardputer/Cardputer-ADV 均同）：依次点击 `a`、`b`、Backspace，再发送 `Fn+Backspace` chord；所有键盘事件由虚拟键盘控制器进入真实 `Keyboard.cpp` 路径。
- 结果：

| 板卡 / 版本 | 场景 | 结果 |
| --- | --- | --- |
| Cardputer `board=14`, M5GFX 0.3.2 | PR head 无 `setRotation` | `width=240 height=135 rotation=0`（PASS） |
| Cardputer `board=14`, M5GFX 0.3.2 | base 有 `setRotation(1)` | `width=135 height=240 rotation=1`（复现竖屏） |
| Cardputer-ADV `board=24`, M5GFX 0.3.2 | PR head 无 `setRotation` | `width=240 height=135 rotation=0`（PASS） |
| Cardputer-ADV `board=24`, M5GFX 0.3.2 | base 有 `setRotation(1)` | `width=135 height=240 rotation=1`（复现竖屏） |
| Cardputer `board=14`, M5GFX 0.2.36 | PR head / base | 均为 `width=240 height=135 rotation=1`（兼容 PASS） |
| Cardputer `board=14`, M5GFX 0.2.10 | PR head / base | 均为 `width=240 height=135 rotation=1`（兼容 PASS） |
| Cardputer / Cardputer-ADV, M5GFX 0.3.2 | head 逻辑 `status.backspace`：`a,b,Backspace` | `text` 从 `ab` 变 `a`；Fn+Backspace 只置 `del=1`（PASS） |
| Cardputer / Cardputer-ADV, M5GFX 0.3.2 | base 逻辑 `status.del`：`a,b,Backspace` | `text` 保持 `ab`；仅 Fn+Backspace 后变 `a`（复现缺陷） |
| 构建 `m5stack_cardputer` | PR head 示例（M5GFX/M5Unified 0.3.2） | 7/12 已确认 PASS（SSHClient、button、buzzer、inputText、REPL、ir_nec、multiPress）；剩余 5 个未完成，见 `evidence/compile-summary.txt` |
| 兼容构建 | PR head `inputText` vs tag `1.1.1` / tag `1.2.0` | 1.1.1 FAIL（`no member named 'backspace'`）；1.2.0 PASS |

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | PARTIAL | 7/12 个改动示例在 `m5stack:esp32:m5stack_cardputer` 下用 M5GFX/M5Unified 0.3.2 编译通过；singlePress、usbKeyboard、mic、mic_wav_record、sdcard 未完成构建（NOT RUN）；`inputText` 对 1.1.1/1.2.0 的兼容对照完成 |
| transport | PASS | 虚拟设备串口收到 `PROBE_*` 标记，键盘输入通过虚拟控制器进入固件 |
| device_response | PASS | `Keyboard.keysState()` 实测：普通 Backspace 置 `backspace=1`，Fn+Backspace 置 `del=1` |
| data_behavior | PASS | `status.backspace` 逻辑删除字符，`status.del` 逻辑对单独 Backspace 不删除；两种板卡 A/B 结果一致 |
| visual_or_physical | PARTIAL | 逻辑显示宽高/旋转与 240×135 帧缓冲截图已验证；物理面板朝向与电气/键盘矩阵时序 NOT RUN |

## 验证边界

- 进度：本次主审查任务在时限内超时，未全部完成；以下 `NOT RUN` / 未完成项需人工继续。
- 构建未完成：12 个改动示例中只确认 7 个在 `m5stack:esp32:m5stack_cardputer` + M5GFX/M5Unified 0.3.2 下编译通过，`singlePress`、`usbKeyboard`、`mic`、`mic_wav_record`、`sdcard` 尚未构建；作者自述的 `m5stack-stamps3` 12/12 构建未重复验证。
- 物理硬件 NOT RUN：无 Cardputer/Cardputer-ADV 实机；虚拟设备结果不等同于实体 LCD 方向、实体键盘矩阵、SD 卡物理删除或电气时序。
- 示例完整功能 NOT RUN：未实际运行 `SSHClient` 的 SSH 会话、`REPL` 命令执行或 `inputText` 屏幕交互；探针复用了真实键盘驱动和相同 `status.backspace` 判断，覆盖了字段语义与数据行为。
- 其余仅删除 `setRotation(1)` 的示例未逐个在虚拟设备启动；作者自述 12 个示例在 `m5stack-stamps3` 上以 M5GFX/M5Unified 0.3.2 通过，本评审未重复 `stamps3` 构建，本次在 `m5stack_cardputer` 下复编见编译摘要。
- 版本号选择与是否纳入本 PR 属于维护者决策；本评审未修改上游文件、未 push、未关闭 PR。

## 风险与回滚

- PR 只改示例，不涉及库运行时或 API；回滚为撤销该单 commit。
- 发布风险在于 tag `1.2.0` 的版本元数据仍为 `1.1.1`，Library Manager 用户可能停留在缺少 `backspace` 的 `1.1.1`；需维护者在发布流程中修正 `library.json`/`library.properties` 版本后再发布。
- 本评审仅只读检查，无不可逆操作；临时虚拟设备会话均已停止，未修改其他仓库。
