# M5Unified #488 评审报告：ChainCaptain 共享 ES8311 在 Speaker/Mic 回调间保留对端时钟

## 背景

- 来源：https://github.com/m5stack/M5Unified/pull/488 ，作者 `ainyan03`，英文条目，follow-up to #465。
- 基线 `eafa3f56436bb6e1f1a188a5f62d8ce2deda980a`；PR head `2294a0e9f91446ff1d3f5fc499700e51accd54f2`（1 个 commit）。
- 改动文件：`src/M5Unified.inl`（ChainCaptain 的 Speaker/Mic 使能回调）。
- 条目当时状态：OPEN，0 评论 / 0 review；作者非 m5stack 组织成员（按正常流程验证并回复）；PR CI 37/37 pass。
- 问题：ChainCaptain 的 `M5.Speaker` 与 `M5.Mic` 共享单颗 ES8311 codec 与音频电源轨 `M5IOE1` G5。base 中：
  - `_speaker_enabled_cb_chain_captain(true)` 固定写 `0x01=0xB5`（清掉 ADC 时钟），即使 `Speaker.begin()` 在 `_setup_i2s()` 失败回滚也会打断正在进行的采集；
  - `_microphone_enabled_cb_chain_captain(true)` 固定写 `0x01=0xBA`（清掉 DAC 时钟），其 disable 路径写 `0x00=0x00` 关闭整个 codec，打断正在播放的 Speaker；
  - 两个回调在 enable 路径都丢弃 `digitalWrite()` 与 `in_i2c_bulk_write()` 的错误。

## 代码审查

- PR 引入 `chain_captain_spk_codec_active` / `chain_captain_mic_codec_active` 两个 `std::atomic<bool>`，并与 `Speaker.isRunning()` / `Mic.isRunning()` 同时判断，避免外部 I2S 配置（未挂内置回调）干扰共享轨判断。
- enable 路径：
  - 对端 active 时 `0x01` 写 `0xBF`（0xB5 | 0xBA，同时保留 DAC 与 ADC 时钟），跳过对端已供电时的冗余 rail delay；
  - `M5IOE1` G5 写失败或 ES8311 bulk write 失败立即返回 `false`；GPIO21（AW8737A PA）与 active 标志仅在全部成功后置位。
  - 失败返回后 `Speaker_Class` / `Mic_Class` 已有的回滚路径会以 `false` 再次调用回调，撤销 rail/功放并恢复对端状态。
- disable 路径：
  - Speaker 关闭且 Mic 仍 active：只写 `0x12=0x02`（DAC power-down）与 `0x01=0xBA`（保留 ADC 时钟），拉低 PA GPIO21，保持 G5 供电；
  - Mic 关闭且 Speaker 仍 active：只写 `0x0E=0x6A`（关闭 ADC）与 `0x01=0xB5`（保留 DAC 时钟），不关 codec CSM、保持 G5 与 PA；
  - 对端不 active 时沿用原行为（Speaker 关闭 G5；Mic 写 `0x0D=0xFC, 0x0E=0x6A, 0x00=0x00`）。
- 与 `#465` 引入的回滚契约一致：回调 `false` 可重复接收，active 标志在 disable 开头清零，不会在对端仍活跃时被误判。
- 未新增 API、未持久化状态；改动仅在 `CONFIG_IDF_TARGET_ESP32S3` 下编译，影响面限于 ChainCaptain 的内置 codec 回调。

## 构建

- `arduino-cli 1.6.0`，`m5stack:esp32 3.3.10-a`，M5GFX `0.3.3` @ `7e0ca26`。
- 目标 `m5stack:esp32:m5stack_chain_captain`（ESP32-S3，16MB flash）。
- 探针：`code/probe/pr488_probe.ino`，通过 `PROBE_TAG_ID` 区分 base/head 镜像。
- base/head 均 0 错误 0 告警；merged BIN（16MB）：

  | 版本 | merged BIN SHA256 |
  | --- | --- |
  | base | `7813b19ab282f87c9bc13fb91f6e6e1fab09ff9a8842d298cbafe8bd4df5790d` |
  | head | `600d69169fd4eaec0d4a701720de04c77002e526490ea3cd2d45038c15e6da37` |

- PR CI：37/37 checks pass（Arduino-ESP32 3.x/4.x 与 ESP-IDF 多版本矩阵）。

## 执行

本机 Device Service，`esp32sim` 虚拟设备 `chain-captain`；探针通过 `M5.In_I2C.readRegister` 从 guest 回读 ES8311 寄存器，通过 `M5IOE1` 读写寄存器与 ESP32 GPIO21 输出寄存器观测音频供电轨/功放使能，等待探针打印 `PR488 DONE` 后读取串口并停止会话。

| 角色 | 固件 | 会话 |
| --- | --- | --- |
| base | base merged BIN | `63461fe178a04949b1e018dc830312b6` |
| head | PR head merged BIN | `51c5d94097cd44d9beab334de9c2fd15` |

串口确认两版均识别 `board=32`。

### 1. Speaker 运行中打开 Mic（`M5.Mic.begin()`）

| 观察 | base | head |
| --- | --- | --- |
| `0x01` CLOCK_MANAGER | `BA`（DAC 时钟被清） | `BF`（DAC+ADC 均保留） |
| `0x12` / `0x13` / `0x32` / `0x37` | `00 / 10 / EF / 08` | `00 / 10 / EF / 08` |
| `0x0E` / `0x14` / `0x17` / `0x1C` | `02 / 10 / FF / 6A` | `02 / 10 / FF / 6A` |
| G5 / GPIO21 | `1 / 1` | `1 / 1` |

### 2. Speaker 仍运行，`M5.Mic.end()`

| 观察 | base | head |
| --- | --- | --- |
| `0x00` CSM | `00`（整个 codec 断电） | `80`（保持上电） |
| `0x01` | `BA` | `B5`（恢复 DAC 时钟） |
| `0x0D` / `0x0E` | `FC / 6A` | `01 / 6A` |
| `0x12` | `00` | `00` |
| G5 / GPIO21 | `1 / 1` | `1 / 1` |

### 3. Mic 运行中打开 Speaker（`M5.Speaker.begin()`）

| 观察 | base | head |
| --- | --- | --- |
| `0x01` | `B5`（ADC 时钟被清） | `BF`（DAC+ADC 均保留） |
| `0x0E` / `0x14` / `0x17` / `0x1C` | `02 / 10 / FF / 6A` | `02 / 10 / FF / 6A` |
| `0x12` / `0x13` / `0x32` / `0x37` | `00 / 10 / EF / 08` | `00 / 10 / EF / 08` |
| G5 / GPIO21 | `1 / 1` | `1 / 1` |

### 4. Mic 仍运行，`M5.Speaker.end()`

| 观察 | base | head |
| --- | --- | --- |
| `0x01` | `B5`（ADC 时钟仍被清） | `BA`（恢复 Mic 时钟） |
| `0x12` | `00`（DAC 仍上电） | `02`（仅关本地 DAC） |
| `0x0E` / `0x14` / `0x17` / `0x1C` | `02 / 10 / FF / 6A` | `02 / 10 / FF / 6A` |
| G5 / GPIO21 | `1 / 0` | `1 / 0` |
| `mic_run` | `1` | `1` |

### 5. Mic 录音中 `Speaker.begin()` 失败（两种触发）

- 触发 A：`Speaker.config().pin_data_out = -1`，`Speaker.begin()` 在 `_setup_i2s()` 失败，返回 `ok=0`。
- 触发 B：先 `i2s_new_channel(port=0)` 占住 I2S0，`Speaker.begin()` 返回 `ok=0`。

| 观察 | base | head |
| --- | --- | --- |
| `begin` 结果 / `spk_run` / `mic_run`（A） | `0 / 0 / 1` | `0 / 0 / 1` |
| 失败后 `0x01`（A） | `B5`（清 ADC 时钟） | `BA`（保留 ADC 时钟） |
| 失败后 `0x12`（A） | `00`（DAC 上电残留） | `02`（回滚关 DAC） |
| `begin` 结果 / `spk_run` / `mic_run`（B） | `0 / 0 / 1` | `0 / 0 / 1` |
| 失败后 `0x01`（B） | `B5` | `BA` |
| 失败后 G5 / GPIO21 | `1 / 0` | `1 / 0` |

head 在两种失败触发下都保留 Mic 时钟掩码 `0x01=0xBA`、保持音频供电轨 G5，并且 PA GPIO21 未保持开启；base 则把 `0x01` 写成 `0xB5` 打断采集时钟。

### 6. I2C / M5IOE1 写失败传播

代码级核对 `src/M5Unified.inl:849-867`、`:1444-1462`：`getIOExpander(0).digitalWrite(M5IOE1_Class::gpio5, true)` 与 `in_i2c_bulk_write(es8311_i2c_addr0, ..., 100000, 3)` 任一返回 `false` 时回调直接返回 `false`，`m5gfx::gpio_hi(GPIO_NUM_21)` 与 active 标志仅在成功后执行；随后 `Speaker_Class` / `Mic_Class` 回滚会以 `false` 再次调用回调。该失败注入未在虚拟设备上执行。

## 构建与 CI

- 本地 base/head 探针均 0 错误 0 告警编译通过。
- PR CI 37/37 pass。
- `git apply --check patches/0001-pr488.diff` 对 base `eafa3f5` 通过。

## 交付

- GitHub 评论（英文，唯一一条）：https://github.com/m5stack/M5Unified/pull/488#issuecomment-8277411642
- PR 保持 `OPEN`。

## 结论

PR 中 enable 保留对端时钟掩码、disable 仅关闭本地转换器并恢复对端掩码、以及 enable 失败传播的逻辑，与虚拟 ChainCaptain 的 base/head 寄存器对照结果一致；未发现阻塞问题。建议合并。

## 未覆盖

- `hardware validation`：NOT RUN；本机无对应实机，真实 ES8311 模拟声学、PCM 采集/播放内容与电气特性未测，作者正文的实机测试未由本记录独立复现。
- 虚拟设备只建模 ES8311 寄存器文件、M5IOE1 状态与 GPIO21，不建模真实音频 PCM 数据；寄存器值证明时钟/电源位设置，不等同于声学输入输出测量。
- I2C / M5IOE1 写失败注入：NOT RUN（代码级核对）。
- 其他板卡：PR 未改动其回调；未做额外运行时回归。
- 外部 I2S Speaker/Mic 配置（不挂内置回调）：仅代码级检查 active 标志与 `isRunning()` 同时成立的条件。
- 并发 `Mic.begin()` 与 `Speaker.end()` 竞态：NOT RUN（既有边界）。
- 本地 ESP-IDF 组件构建：NOT RUN（由 PR CI 覆盖）。

## 风险与回滚

- 影响面仅 ESP32-S3 的 ChainCaptain 内置 Speaker/Mic 回调；无 API 变化、无持久化状态变化。
- 行为变化是共享 codec 上对端仍活跃时保留其时钟/供电，并在关闭一端时只关闭本地 DAC/ADC。
- 回滚：撤销该 commit 即可。
