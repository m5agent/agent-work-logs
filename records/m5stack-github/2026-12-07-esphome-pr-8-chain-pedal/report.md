# m5stack/esphome PR #8 Chain Pedal 评审报告

## 背景

- 来源：https://github.com/m5stack/esphome/pull/8，作者 New-Kringster，PR
  head `2ab4731040efca7b73aa336330ba94b9e1da0ebd`，base
  `feat-m5-chain` `02edef3c35d7431d0ced8b8f6932f929bb47a5d8`，15 个新文件、873 行。
- 现象或需求：新增 `m5_chain_pedal` 组件，把 Chain Pedal 的按下状态、开关状态、
  click 事件、工作模式选择（单点/开关）和 4 颗 RGB LED 接入 ESPHome；PR 正文称已在
  Chain Captain 上实测工作模式、LED 和两种模式下的按键。
- 目标：只读评审协议、状态机、并发/优先级和测试覆盖，按硬件 > 虚拟设备 >
  host > code 的顺序取证；不改动 PR、不 push、不关闭。

## 结论

- 状态：`PARTIAL`。目标构建和 PR 自带 10 个 host 测试通过；复现出一个功能性缺陷，
  另有一个前向兼容问题和一个代码归属/索引缺口。
- 关键判断：
  1. **连续 LED 帧会让 `pressed` 二值传感器饿死。** `PedalJob` 把
     `PEDAL_JOB_BRIGHTNESS=4`、`PEDAL_JOB_LEDS=5` 排在
     `PEDAL_JOB_READ_BUTTON=6` 之前；`send_next_job_()` 取最低 pending 位；
     `set_leds()` 每帧都会重新置 `PEDAL_JOB_LEDS`。灯效运行时，LED 响应回来时下一个
     LED job 已经在排队，按钮轮询即使入队也排不上。另一个独立问题是按钮轮询唯一的
     入队点是 `poll_next_()`，而 base 调度器在实例 `request_pending_` 时不会调用
     它；多跳链上 LED 往返时间可能大于灯效帧周期，这个门会一直关着。
     host 复现两种变体：手动入队时 0 次按钮读；按 base 调度器门建模时
     `poll_next_()` 从不被调用。两者都是 10 次 LED 请求、0 次
     `GET_BUTTON_STATE`，`pressed` 不更新。修复需要同时给按钮读独立的到期时间
     （不能只依赖 `poll_next_`）并把它排在 LED 帧任务之前。
  2. **灯组件仍用 2026.11 之前的 AddressableLight API。**
     `m5_chain_pedal_light.h:24` 的 `get_view_internal()` / `ESPColorView` 在当前
     `dev`（`450cc2da7`）已不存在，重新基于 dev 构建会在第 24 行报
     `marked 'override', but does not override`。这不是本 PR 独有的问题：
     `m5_chain_rgb`、`m5_chain_mono` 在同一分支上也用旧 API；Voice Pyramid 已在
     PR #7 单独迁移。
  3. **CODEOWNERS 未重新生成。** 基线的 `--check` 已经失败，PR 又缺了
     `esphome/components/m5_chain_pedal/* @Jasionf` 这一行。
- 改动范围：无代码改动；只读评审、host 测试、目标构建和 dev rebase 构建。

## 证据

### 代码或配置

- `esphome/components/m5_chain_pedal/m5_chain_pedal.h:31-41`：`PedalJob` 顺序。
- `m5_chain_pedal.cpp:67-74`：`set_leds()` 每帧重排 brightness/LEDS。
- `m5_chain_pedal.cpp:76-82`：`poll_next_()` 只排 READ_BUTTON。
- `m5_chain_pedal.cpp:84-94`：`send_next_job_()` 取最低位。
- `esphome/components/m5_chain_pedal/light/m5_chain_pedal_light.h:24-27`：旧
  AddressableLight API。
- 协议对照见 `evidence/protocol-crosscheck.txt`：`m5stack/M5Chain@277dcfe8`
  的 `ChainPedal.hpp/.cpp`、`ChainCommon.hpp/.cpp`。

### 执行

- 环境：macOS arm64；ESPHome 2026.11.0-dev（PR checkout）；ESP-IDF 5.5.6 目标
  构建；host target + MockUART 测试。
- 命令与结果：
  - `esphome compile code/pedal-build.yaml`（esp32dev / esp-idf 5.5.6）→
    `INFO Successfully compiled program.`，bin `0x35ec0`，RAM 13.0 %，
    Flash 12.0 %。
  - `python script/cpp_unit_test.py m5_chain_pedal`（PR 自带 10 个测试）→
    10/10 通过。主机 `CLOCK_MONOTONIC` 已运行 42 天，`m5_chain_base` 的初始
    `next_allowed_at=0` 与 `millis()` 的有符号比较会在 >2^31 ms 时压掉首个请求，
    因此本地把 bus 创建时的 `next_allowed_at` 初始化为 `millis()`；这是 base
    的 host-clock 问题，不是 PR 改动。见 `evidence/host-tests.txt`。
  - 追加 `tests/components/m5_chain_pedal/starvation_test.cpp`（见 `code/`），
    每个 poll 周期写一帧 LED 并应答 → `button_reads=0 total_writes=10`，
    测试失败。见 `evidence/host-pressed-starvation.txt`。
  - 当前 `dev` + `m5_chain_base`/`m5_chain_pedal` 构建 → 第 24/26 行报
    `get_view_internal` override 和 `ESPColorView` 转换错误，ninja 失败。
    见 `evidence/build-current-dev.txt`。
  - `script/build_codeowners.py --check` → 基线已失败；PR 重新生成会新增
    `m5_chain_pedal/* @Jasionf` 一行。见 `evidence/codeowners-check.txt`。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build (target, feat-m5-chain) | PASS | esp32dev + ESP-IDF 5.5.6 编译成功，bin/RAM/Flash 见 `evidence/build-esp32-target.txt` |
| build (current dev rebase) | FAIL | `m5_chain_pedal_light.h:24` 旧 API，见 `evidence/build-current-dev.txt` |
| host unit tests (PR suite) | PASS | 10/10，见 `evidence/host-tests.txt` |
| host pressed-poll starvation | FAIL | 两种变体均为 10 LED 请求 / 0 按钮请求，见 `evidence/host-pressed-starvation.txt` |
| protocol cross-check | PASS | 命令码、载荷、事件位与 `M5Chain@277dcfe8` 一致 |
| codeowners | FAIL | 基线已失败；新增组件行缺失 |
| virtual-device | NOT RUN | Device Service 有 `chain-captain` profile，但 `service_features` 无 Chain 总线/Pedal 外设模型 |
| hardware | NOT RUN | 本机无 Chain Pedal；作者 Chain Captain 实测为唯一硬件证据 |

## 验证边界

- 没有在 Chain Captain + Chain Pedal 实机上复验；作者正文的硬件结论只作为作者证据引用。
- 没有做虚拟设备验证：`chain-captain` profile 能启动，但没有 Chain 节点/Pedal
  模型，无法注入按下或读取 LED 帧；即使启动也只能看到缺设备超时。
- 灯效导致 `pressed` 饿死是在 host harness 上复现的，未在真实灯效频率和真实
  Chain 总线上测量；但从调度代码看，灯效连续写帧时同样成立。
- 2026.11 灯 API 迁移是分支级问题，本 PR 的目标分支尚未 rebase；本记录只证明
  “基于当前 dev 会编译失败”，不把该问题归因给作者。

## 风险与回滚

- 只读评审，无代码、无仓库改动、无 push。
- 建议修复方向：给 `pressed` 读一个独立的到期时间（例如在 `set_leds()`/`loop()`
  里按 `millis()` 与 `get_update_interval()` 入队），不要只依赖 `poll_next_()`；
  同时把 `PEDAL_JOB_READ_BUTTON` 调到 `PEDAL_JOB_BRIGHTNESS` /
  `PEDAL_JOB_LEDS` 之前（例如放在 READ_SWITCH 之后）。
  灯组件按 `ESPColorAccessor`/`BufferColorAccessor` 迁移；重新生成 CODEOWNERS。
