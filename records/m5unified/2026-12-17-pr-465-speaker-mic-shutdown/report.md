# M5Unified #465 评审报告：录音中关闭 Speaker 保留共享供电、begin() 失败回收

## 背景

- 来源：https://github.com/m5stack/M5Unified/pull/465 ，作者 `ainyan03`，英文条目。
- 基线 `21b31e49cc105870e8b937592fd502a9a41e2484`；PR head `4dc3bf696a51e787ff8272f093293f1b75180e14`（两个 commit：`88b56a0`、`4dc3bf6`）。
- 改动文件：`src/M5Unified.inl`、`src/utility/Speaker_Class.hpp`、`src/utility/Speaker_Class.inl`。
- 条目当时状态：OPEN，无评论；作者非 m5stack 组织成员；PR CI 36/36 SUCCESS。

## PR 改动

1. **PaperColor / ChainCaptain：录音中 `Speaker.end()` 不切断共享供电**
   - `_speaker_enabled_cb_papercolor()`（`src/M5Unified.inl:701` 附近）：`enabled=false` 时先拉低功放使能 GPIO46；仅当 `!self->Mic.isRunning()` 才拉低 codec 使能 GPIO45。
   - `_speaker_enabled_cb_chain_captain()`（`src/M5Unified.inl:788` 附近）：`enabled=false` 时拉低 GPIO21（AW8737A 使能）；仅当 `!self->Mic.isRunning()` 才通过 M5IOE1 G5 关闭音频供电。
2. **`Speaker_Class::_begin_raw()` 失败回收**（`src/utility/Speaker_Class.inl`）：
   - 使能回调返回失败时不再继续 `_setup_i2s()`；
   - 使能回调成功但 `_setup_i2s()` 失败时，补调使能回调 `false` 以撤销已上电的功放/电源；
   - 头文件注释明确失败路径也会以 `false` 调用回调，`false` 必须可重复接收。
   - 与 `Mic_Class::_begin_locked()` 既有失败回收方式一致。

## 代码审查

- 原失败路径 `res = (ESP_OK == _setup_i2s()) && res;` 有两个问题：回调失败仍执行 I2S 初始化并可能遗留通道；I2S 初始化失败时不撤销回调打开的电源。新逻辑分别修正，且 `_setup_i2s()` 自身失败已自行清理通道（Tab5 运行时验证）。
- 只有 `_speaker_enabled_cb_tab5()` 可能主动返回 `false`（`pin_data_out != 26`），且 `false` 分支在该条件下也提前返回，无额外副作用；其余板卡回调恒返回 `true`，失败路径补调 `false` 时对应的是此前已成功的 `true`。
- PaperColor/ChainCaptain 的 `Mic.isRunning()` 判断与作者正文 Notes 一致：录音停止后共享线保持到下一次 `Speaker.end()`；并发 `Mic.begin()` 窗口仍存在；ChainCaptain 录音中失败的 `Speaker.begin()` 仍会因 codec 重配影响采集。上述均是作者已声明的边界，不构成本 PR 回归。
- 重复/异常调用 `false` 的说明已进入头文件契约；未发现新的锁序或重入问题（失败路径仍在请求/begin 锁内调用回调）。

## 构建

- `arduino-cli 1.6.0`，Arduino-ESP32 `3.3.13`，M5GFX `0.3.1` @ `fcb8c97`。
- S3 目标（PaperColor / StopWatch / ChainCaptain 探针）：
  `esp32:esp32:m5stack_stamp_s3:FlashSize=16M,PartitionScheme=app3M_fat9M_16MB,PSRAM=opi`，
  `compiler.cpp.extra_flags=-DPROBE_TAG_ID=<n>`。
- P4 目标（Tab5 探针）：`esp32:esp32:m5stack_tab5`，`-DPROBE_TAG_ID=<n>`。
- 探针每个设备/变体使用不同 tag 使镜像 SHA 唯一，便于 Device Service 按设备导入。

| 目标 | 变体 | merged BIN SHA256 |
| --- | --- | --- |
| papercolor | base | `f7a35f7022be8ab2fa0cc74164c4331de73d2ea3226857dc54a1de044124e749` |
| papercolor | PR | `0d164e1b78bb0415ff75cec2868155d51e1814265ec83d4a3356a85d09d251bc` |
| stopwatch | base | `4186e5665026f97d90ba7437e9207c0210bd2acd5c3996738108c2712a6b21ac` |
| stopwatch | PR | `977d97cd6d691533c7d56239781bf6f81f243ffda894edaa55931035f69f3475` |
| chain-captain | base | `3c7a4b46ef524cdabe7a1a1ba9c743023e998e8f35031b3ed20b407b0eafac74` |
| chain-captain | PR | `25094312423df256b4653a6506df89526b262f8d3c1a757eeffa3eb5457c480e` |
| tab5 | base | `d9b9bffb7b5ca739c8f56d9690814a094c4d57d0cce29d870bccb210ddc7766a` |
| tab5 | PR | `c2462e880d3c3b1b5cfbda8acb221db9e563c7c37bdac5ea91dabfa319e79dd2` |

## 执行

本机 Device Service，四个设备均使用 `esp32sim` 运行时（runtime commit `3266dad3`）；每个会话创建后等待探针打印 `PROBE DONE`，读取串口，保存日志后以 `purge=false` 停止。

| 角色 | 设备 | 固件 | 会话 |
| --- | --- | --- | --- |
| papercolor base | papercolor | base | `b9027aba8e0746c992bac22666c172bd` |
| papercolor PR | papercolor | PR | `dc96cc10982a4260909769bacb9841f0` |
| stopwatch base | stopwatch | base | `6c04bf4e3a8e430b8b8dbe1fbeeea806` |
| stopwatch PR | stopwatch | PR | `cf9c2a148ffd466a9e0aeb1404f6c529` |
| chain-captain base | chain-captain | base | `5efe149d60f54c0f9d33a48b2c7849f4` |
| chain-captain PR | chain-captain | PR | `adc0a6e9baf2402c959d0dfa027a6e70` |
| tab5 base | tab5 | base | `1225569263fd45b19a56f8a04c760ab9` |
| tab5 PR | tab5 | PR | `c7b036cc210549aaa59e83db97ca3e16` |

### PaperColor（board 28）

探针：`M5.begin()` → `Mic.begin()` → `Speaker.end()`（录音中）→ `Mic.end()` + `Speaker.end()`，读 GPIO45/46 的 EN/OUT/IN/OD/IE/PD/PU。

| 阶段 | base | PR |
| --- | --- | --- |
| `M5.begin()` 后 GPIO45 | en=0 out=0 in=1 | 同左 |
| `Mic.begin()` 后 GPIO45 | en=1 out=1 in=1 | 同左 |
| 录音中 `Speaker.end()` 后 GPIO45 | en=1 **out=0 in=0** | en=1 **out=1 in=1** |
| 录音中 `Speaker.end()` 后 GPIO46 | en=1 out=0 in=0 | 同左 |
| `Mic.end()` + `Speaker.end()` 后 GPIO45/46 | out=0 / out=0 | out=0 / out=0 |

修复前共享 codec 使能被切断；修复后保留到录音结束后的 `Speaker.end()`。

### ChainCaptain（board 32）

探针：`M5.begin()` → `Mic.begin()` → `Speaker.end()`（录音中）→ `Mic.end()` + `Speaker.end()`，读 M5IOE1 写/读值（G3/G5/G10）与 GPIO21。

| 阶段 | base | PR |
| --- | --- | --- |
| `Mic.begin()` 后 G5 写值 | 1 | 1 |
| 录音中 `Speaker.end()` 后 G5 写值 | **0** | **1** |
| 录音中 `Speaker.end()` 后 GPIO21 | out=0 in=0 | out=0 in=0 |
| `Mic.end()` + `Speaker.end()` 后 G5 写值 | 0 | 0 |

### StopWatch（board 30）

探针：正常 `Speaker.begin()`/`end()` 对照；随后外部占住 I2S0 使 `Speaker.begin()` 失败；再以 `pin_data_out=-1` 使 `_setup_i2s()` 失败；每次读取 M5IOE1 G3（音频供电）/G10（PA）。

| 阶段 | base | PR |
| --- | --- | --- |
| 正常 `Speaker.begin()` 后 G3/G10 | 1 / 1 | 1 / 1 |
| 正常 `Speaker.end()` 后 G3/G10 | 1 / 0 | 1 / 0 |
| 端口被占用导致 begin 失败后 G10 | **1** | **0** |
| 无效输出引脚导致 begin 失败后 G10 | **1** | **0** |
| 失败后 G3 | 1 | 1 |

失败后 base 的功放使能保持为开，直到另行 `Speaker.end()`；PR 立即关闭，且保留 G3 音频供电语义。

### Tab5（board 22）

探针：把 `pin_data_out` 设为非 26（回调因此返回 `false`），调用 `Speaker.begin()`，随后尝试外部 `i2s_new_channel` 检查 I2S0 是否仍被占用；恢复合法配置后验证正常 `Speaker.begin()`。

| 阶段 | base | PR |
| --- | --- | --- |
| 回调失败后 `Speaker.begin()` | ok=0 running=0 | ok=0 running=0 |
| 之后外部 `i2s_new_channel(i2s_port=0)` | **err=261（ESP_ERR_NOT_FOUND）** | **err=0，分配成功** |
| 恢复合法配置后 `Speaker.begin()` | ok=1 running=1 | ok=1 running=1 |

验证了“使能回调失败时不再执行/遗留 I2S 初始化”。

## 构建与 CI

- 本地 8 个变体均 0 编译错误；PR CI 36/36 SUCCESS（Arduino-ESP32 3.0.7/3.2.1/3.3.13/4.0.0 与 IDF 5.2.6/5.3/6.1 等）。
- `git apply --check`：`patches/0001-pr465.diff` 对 base `21b31e4` 通过。

## 交付

- GitHub 评论（英文，唯一一条）：https://github.com/m5stack/M5Unified/pull/465#issuecomment-7797002238 ；PR 保持 `OPEN`。

## 结论

两处修复与问题根因一致，四种板卡的失败/共享供电路径均按预期工作，未发现阻塞问题。建议合并。

## 未覆盖

- `hardware validation`：NOT RUN；本机无对应实机，真实录音 PCM 波形（全零/咔哒声）、ES8311/ES7210 模拟声学与电气特性未测。
- 虚拟设备只覆盖 GPIO 寄存器、M5IOE1 寄存器与 I2S 端口占用状态，不建模真实音频采集内容。
- `Mic.begin()` 与并发 `Speaker.end()` 的竞态：NOT RUN（作者已声明）。
- 自定义 `pin_bck`、绕开 `M5.Speaker` 的自定义 I2S 配置、ChainCaptain IR/模拟音频：NOT RUN。
- 本地 ESP-IDF 组件构建：NOT RUN（PR CI 已覆盖）。

## 风险与回滚

- 影响面仅 ESP32-S3（PaperColor/StopWatch/ChainCaptain）与 ESP32-P4（Tab5）的 Speaker 使能回调及 `Speaker_Class::begin()` 失败路径；无 API 变更、无持久化状态变更。
- 主要行为变化是录音期间共享电源保持开启直到下一次 `Speaker.end()`（作者已在正文声明）。
- 回滚：撤销两个 commit 即可。
