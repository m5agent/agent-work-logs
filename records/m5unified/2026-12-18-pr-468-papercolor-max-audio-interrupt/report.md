# M5Unified #468 复核报告：PaperColor Max 音频电源与中断唤醒

## 背景

- 来源：https://github.com/m5stack/M5Unified/pull/468 ，作者 `hlym123`（m5stack 组织成员），英文条目。
- Base：`develop` `f1a571ffcd63816153c429d3d3711f63ff7e9334`（PR #463 合并提交）；PR head：`c5d221cb45edd7a6b80dcb9ab5787c91848ede0b`。
- 条目状态：OPEN，审查前无评论/无 review；PR CI 36/36 SUCCESS；`mergeable=MERGEABLE`。
- 改动文件：`src/M5Unified.inl`、`src/utility/Power_Class.inl`、`src/utility/imu/BMI270_Class.hpp`、`src/utility/imu/BMI270_Class.inl`。

## PR 改动

1. **PaperColor Max 音频关闭改为 ES8311 寄存器序列**（`src/M5Unified.inl:704-715`）
   - 删除原先“另一方向未运行时关闭 PM1 GPIO4 音频电源”的逻辑；现在 GPIO4 只在使能时打开、不再关闭。
   - 扬声器禁用写 `0x12=0x02`（仅 DAC power-down）。
   - 麦克风禁用写 `0x0D=0xFC, 0x0E=0x6A, 0x00=0x00`（完整 codec standby 序列）。
2. **PaperColor Max GPIO4 RTC 上下拉清理**（`src/M5Unified.inl:2068-2073`）
   - `rtc_gpio_deinit(GPIO_NUM_4)`、`rtc_gpio_pullup_dis`、`rtc_gpio_pulldown_dis` 后配置为普通输入，注释标明 RX8130 open-drain IRQ 有外部上拉。
3. **BMI270 motion IRQ 修复**（`src/utility/imu/BMI270_Class.hpp:100-104`，`BMI270_Class.inl:51-52, 95-134`）
   - 首次使能时保存 `INT1_IO_CTRL(0x53)` 与 `INT_MAP_DATA(0x58)`。
   - 使能成功时清除 `0x58` 低 4 位（INT1 的 data-ready/FIFO 映射），写 `0x53=0x0A` 并置 `INT1_MAP_FEAT(0x56)` bit6。
   - 禁用时恢复保存的 `0x53`/`0x58`，全部成功后才清除 saved 标志；软复位清除 saved 状态。
4. **Power_Class.inl 注释更新**（`src/utility/Power_Class.inl:144`）
   - 仅将 `IP2312U D1 via G18` 改为 `IP2315 D1 via G18` 并删除过时注释；该函数仍返回 `charging | not_charging`，无行为变化。

## 代码审查结论

- **BMI270 逻辑正确**：保存/恢复状态在首次使能时建立，阈值/时长更新不会覆盖原始保存值；禁用可重复调用；恢复失败保留 saved 标志并返回失败。`setMotionInterrupt(false)` 恢复的 `0x58` 是 `begin()` 写入的 `0xFF`，即禁用后回到 `begin()` 默认 data-ready/INT1 映射（与“保持 `begin()` 不变”的要求一致，但若在禁用 motion wake 后直接睡眠，GPIO8/PM1 GPIO4 仍可能按传感器 ODR 脉冲，需作者在 PaperColor Max 实机确认使用方式）。
- **音频共享 codec 并发回归风险**：base 在禁用音频时检查另一方向是否运行（`speaker ? !self->Mic.isRunning() : !self->Speaker.isRunning()`，base `src/M5Unified.inl:710-711`），避免关闭共享音频电源影响另一路径。PR 的 `stop_capture` 无条件写 `0x0D=0xFC`（ES8311 模拟电源全关、`SYSTEM_3` 默认低功耗值）和 `0x00=0x00`（复位数字/CSM/时钟管理状态机），而 `stop_playback` 只写 `0x12=0x02`；因此当扬声器仍在播放时停止麦克风（`Mic.end()` 或 `Mic.begin()` 在回调使能后因 I2S/端口初始化失败而回收）会一并停止播放。建议：保留共享路径判断，仅在 `!self->Speaker.isRunning()` 时使用完整 standby；或麦克风关闭只做 ADC 方向 power-down（如 `0x0E=0x62`/`0x02` + SDP_OUT mute）而不关 CSM/模拟电源。该结论为代码级判断，受限于无 PaperColor Max 虚拟设备/实机。
- **GPIO4 RTC pulls**：M5GFX `pinMode(input_pullup)` 对 RTC GPIO 会调用 `rtc_gpio_pullup_en`；PR 在 `pinMode(input)` 前显式 deinit 并关闭上下拉，最终 `pinMode(input)` 也关闭上下拉，配置结果与注释意图一致。已通过 ESP32-S3 编译；是否消除立即唤醒无法在现有虚拟设备验证。
- **布局/接口影响**：未扩展公共 API；`BMI270_Class` 增加 3 个受保护成员；`_speaker_enabled_cb_papercolormax` 与 `_microphone_enabled_cb_papercolormax` 行为仅影响 PaperColor Max（ESP32-S3）。

## 执行与证据

### 构建

- 工具链：`arduino-cli 1.6.0`，Arduino-ESP32 `3.3.13`，`esp32:esp32:esp32s3:FlashSize=8M,PSRAM=opi,PartitionScheme=default`。
- M5GFX：`8d92587c9f3e48793d0d7aae5b0cfabf7b53be09`（基于 M5GFX develop `d16677c`，含 `board_M5PaperColorMax = 36`）。
- 探针：`code/probe468.ino`，强制 `-DM5GFX_BOARD=26`（StickS3）以便在 `sticks3` 虚拟设备运行 BMI270 探针。
- base/PR head 均编译通过；merged BIN SHA256 见 `evidence/build.txt`。
- 源码一致性：`check_inl_sources.py` 输出 `M5Unified.cpp: 39 files included directly, 40 reachable, 40 *.inl under src; OK`。

### 虚拟设备执行

本机 Device Service，`sticks3` 设备，`runtime=esp32sim`，每个会话运行至串口出现 `PROBE DONE` 后删除会话。

| 角色 | 固件 SHA256 | 会话 |
| --- | --- | --- |
| PR head | `19700aa50ef7befd79d9e1c8258142af6a3d97db5c52dfc31a8952fdd08332d9` | `b21c800aab03453e982649f851ef1cc1` |
| base | `f9866d6aebcf5e40b6312aac8f67997f627ddd5271760f8a6376339eaff4bdfb` | `58276370a4994c838deadc45f7e389b7` |

probe 输出（`board=26 imu=6`，即 StickS3 BMI270）：

| 阶段 | base | PR head |
| --- | --- | --- |
| `after_begin` | `0x58=0xFF 0x53=0x00 0x56=0x00` | `0x58=0xFF 0x53=0x00 0x56=0x00` |
| `after_enable1` | `0x58=0xFF 0x53=0x0A 0x56=0x40` | `0x58=0xF0 0x53=0x0A 0x56=0x40` |
| `after_enable2_update` | `0x58=0xFF 0x53=0x0A 0x56=0x40` | `0x58=0xF0 0x53=0x0A 0x56=0x40` |
| `after_disable1` | `0x58=0xFF 0x53=0x0A 0x56=0x00` | `0x58=0xFF 0x53=0x00 0x56=0x00` |
| `after_disable2`（幂等） | `0x58=0xFF 0x53=0x0A 0x56=0x00` | `0x58=0xFF 0x53=0x00 0x56=0x00` |
| `after_enable3` / `after_disable3` | 同 enable1 / disable1 | 同 enable1 / disable1 |

说明：`sticks3` 是共享 `BMI270_Class` 实现路径的替代设备，不产生 BMI270 INT1 边沿；寄存器变化验证了 PR 的映射清除与禁用恢复。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | PASS | PR head、base 均编译通过；PR CI 36/36 SUCCESS；`check_inl_sources.py` OK |
| transport | PASS | `sticks3` 虚拟设备串口输出 `PROBE DONE` |
| device_response | PASS | BMI270 `0x58/0x53/0x56` 回读符合 PR 逻辑 |
| data_behavior | PARTIAL | BMI270 寄存器路径验证；PaperColor Max 音频与 GPIO4 未运行时验证 |
| visual_or_physical | NOT RUN | 无 PaperColor Max 实机，Device Service 无 `papercolor-max` profile |

## 验证边界

- 实时 Device Service 设备列表（`GET /api/v1/devices`）中纸类设备只有 `m5paper`、`papercolor`、`paperdiy`、`papermono`、`papers3`，没有 `papercolor-max`；未借用 `papercolor`，因为它是另一款 400×600 E Ink Spectra 6 板卡，硬件与 codec 接线不同。
- 因此音频 codec 的 ES8311 standby 序列、GPIO4 唤醒和睡眠保持为 code-level verification（加 S3 编译检查），未在虚拟设备或实机运行。
- `sticks3` 模型没有 BMI270 INT1 边沿、没有 `papercolor-max` 的 PM1/RX8130/ES8311 模型，故唤醒与录音音频内容均为 NOT RUN。
- 无 PaperColor Max 原理图网络表用于确认 GPIO4 外部上拉与 PM1/IP2315 连接。

## 交付

- 只读评审：未修改上游 PR 分支，未关闭 PR，未 push 代码；GitHub 评论（英文，唯一一条）：https://github.com/m5stack/M5Unified/pull/468#issuecomment-7828539496 ；PR 保持 `OPEN`。
- 风险与回滚：本次仅审查与取证，无仓库改动；如作者否决麦克风 standby 建议，可维持现有 PR head，但需确认扬声器与麦克风并发路径的使用约定。
