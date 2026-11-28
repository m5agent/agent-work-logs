# M5Unified #457 评审报告：板卡探测后释放 GPIO46

## 背景

- 来源：https://github.com/m5stack/M5Unified/pull/457 ，作者 `ainyan03`，修复
  https://github.com/m5stack/M5Unified/issues/456 。
- #456 的现象：Cardputer ADV 上 `M5.begin()` 把 GPIO46 置为输出并驱动高（电源保持脚逻辑），
  板卡识别后没有恢复；GPIO46 同时是 ES8311 的 ASDOUT（麦克风数据），结果录音读到的样本恒定。
  此前的分诊已用虚拟设备寄存器证据确认根因，并记录了一个“把三块板加入
  `gpio46_backup.restore()` 列表”的最小修复建议
  （https://github.com/m5stack/M5Unified/issues/456#issuecomment-7238003087）。
- 本 PR 没有复用 `restore()`，而是对三块板显式 `pinMode(GPIO_NUM_46, input_pulldown)`。理由写在
  代码注释和 PR 正文里：软件复位后 GPIO 寄存器可能保留上一次运行的高输出，此时“恢复保存值”
  会把高输出恢复回来。本次评审验证：改动是否正确、覆盖是否完整、这个设计前提是否成立。

## PR 改动

单文件 `src/M5Unified.hpp`（+15/−4，1 个 commit）：

- 注释更新：电源保持板列表补上 AirQ；说明麦克风数据脚会在识别后释放。
- 在板卡识别后的 GPIO46 处理 `switch` 中新增三个分支（`src/M5Unified.hpp:442-446`）：

```cpp
      case board_t::board_M5Cardputer:
      case board_t::board_M5CardputerADV:
      case board_t::board_M5PaperMono:
        m5gfx::pinMode(GPIO_NUM_46, m5gfx::pin_mode_t::input_pulldown);
        break;
```

- 该 `switch` 的条件是 `gpio46_hold ? board : board_unknown`（`src/M5Unified.hpp:427`），即只有
  “探测前确实执行过 GPIO46 电源保持”时才进入。`gpio46_hold` 在应用已先调用
  `M5.Display.init()` 时为 false（`src/M5Unified.hpp:357-364`），这种路径本 PR 不触碰。

## 代码审查

### 覆盖范围

`GPIO_NUM_46` 在 M5Unified 中的用途：

| 位置 | 用途 | 是否受影响 |
| --- | --- | --- |
| `src/M5Unified.inl:294-297` | Dial / Capsule / AirQ / DinMeter 电源保持 | 否（仍走 `default`，保持原行为） |
| `src/M5Unified.inl:709` | PaperColor 扬声器使能 | 否（不同板卡） |
| `src/M5Unified.inl:2199-2206` | PaperMono PDM 麦克风数据 | 是（本 PR 覆盖） |
| `src/M5Unified.inl:2242-2248` | Cardputer PDM 麦克风数据 | 是（本 PR 覆盖） |
| `src/M5Unified.inl:2250-2256` | Cardputer ADV ES8311 ASDOUT | 是（本 PR 覆盖） |

没有遗漏的“GPIO46 作麦克风输入”的板卡；以 GPIO46 作显示总线（StopWatch QSPI io2）或电源保持的
板卡不在新分支里，代码路径未改动。

### 释放语义

M5GFX 0.3.0 的 `pinMode(input_pulldown)`（`src/lgfx/v1/platforms/esp32/common.inl:619-655`）对非
output 模式会：置 IO_MUX `FUN_IE`、`FUN_PD`，使能 `PAD_DRIVER`（开漏，第 648 行），把输出数据
置高（第 652-654 行），并**置位** `GPIO_ENABLE`（第 655-656 行）。因此 PR 执行后寄存器特征是：

- `GPIO_ENABLE1` bit14 = 1（没有清输出使能）
- `GPIO_OUT1` bit14 = 1
- `GPIO_PIN46.PAD_DRIVER` = 1（开漏）
- `IO_MUX_GPIO46`：`FUN_IE=1, FUN_PD=1, FUN_PU=0`

开漏 + 输出高 = 高阻，加上下拉，引脚确实被释放；但这与 #456 分诊里“加入 restore 列表后
`EN46` 变 0”的寄存器表现不同。对麦克风输入没有功能风险，但任何用 `GPIO_ENABLE1` 做断言的检查
（包括模拟器/CI 自检）会看不到释放。这一差异在评审回复中作为 note 说明，不作为阻塞项。

### 设计前提（restore vs 强制下拉）

`gpio46_backup` 在 `M5.begin()` 开头、电源保持之前备份引脚状态（`src/M5Unified.hpp:366`）。
如果备份时引脚已经是推挽高输出，`restore()` 会把高输出恢复回来。用一个“在 `M5.begin()` 之前
把 GPIO46 主动置为推挽高输出”的 sketch 构造了这种 saved state：

- PR 版本：`M5.begin()` 后 `OD=1, PD=1`，PaperMono 运行时 `IN46=0`（释放）。
- restore-only 对照（把三块板加进现有 `gpio46_backup.restore()` 分支）：`OD=0, PD=0`，
  `IN46=1`（仍是推挽高输出）。

因此 PR 的取舍是成立的，比单纯扩充 restore 列表更稳。需要注意：本次没有执行 `esp_restart()`
本身，也没有验证“软件复位后 GPIO 寄存器保留”这一硬件前提；对照实验构造的是等价的 saved
state。PR 正文说该前提在 Cardputer ADV 实机上验证过，本次不做独立确认。

### 边界

- 应用先调用 `M5.Display.init()` 时，探测前的保持被跳过（`gpio46_hold=false`），本 PR 也不会强制
  释放。若上一次运行遗留高输出，该路径仍不会清理；这是 PR 明确保留的豁免路径，不是本 PR 引入的
  回归。
- 只在 ESP32-S3 编译单元内生效；其他目标无改动。

## 构建

| 变体 | M5Unified 源码 | merged BIN SHA-256 |
| --- | --- | --- |
| base | `24a35357b16809fff83b14a2d0a83a3bdd702ac4` | `ecdf98e6ca01087216baf408361a1b9f680ae39b8dc11a39f35d1aa544a0fb1e` |
| PR | `3ee22c7065a3ec66929eb0fc30de27313aeb431e` | `91e297e6b852dcdd5137530a9fb133f7ef2b91cf10aebd2b5740b519b5174183` |
| PR + 预置高输出 sketch | 同上 | `74a91acc785bd9a0fb083a2de4b4891ce686373d1f9ab6c756060ccc452fcce4` |
| restore-only 对照 + 预置高输出 sketch | base + `patches/0002` | `ba63d505fc52724fdb3c3311a9a0a58e2ffbc382897ad0d099c0440aeef3b497` |

- `arduino-cli 1.6.0`，FQBN `esp32:esp32:m5stack_cardputer`，M5GFX 0.3.0 固定为
  `28d47949bdc84f30881623476f555398e2194313`；四次构建均成功，0 warning。
- PR 的 GitHub CI 全部通过：IDF 5.2.6 / 5.3 / 6.1，Arduino-ESP32 3.0.7 / 3.2.1 / 3.3.13 / 4.0.0
  的 esp32 / s3 / c3 / c5 / c6 / h2 / p4 等 20+ job。
- 本地未跑 ESP-IDF 组件构建（由 CI 覆盖）。

## 执行

- 本机 Device Service，`esp32sim` 运行时用于 Cardputer / Cardputer ADV，`qemu` 运行时用于
  PaperMono；同一 merged BIN 可在三个 profile 上启动，检测到的 board id 分别为 14 / 24 / 29。
- sketch 在 `M5.begin()` 前后、`M5.Mic.begin()` 后读取 `GPIO_ENABLE1_REG`（0x6000402C）、
  `GPIO_OUT1_REG`（0x60004010）、`GPIO_IN1_REG`（0x60004040）、`GPIO_PIN46_REG`（0x6000412C）
  和 `IO_MUX_GPIO46_REG`（0x600040BC）。
- 冷启动 sketch 在 `M5.begin()` 后留了 6 秒窗口，尝试用 440 Hz WAV 做 `audio.inject`；`esp32sim`
  返回 `not_supported_on_runtime`，因此麦克风音频回环未验证（`M5.Mic.record()` 能启动，
  样本全 0，不能说明音频正确）。
- 串口日志由服务端保留；控制台把每行镜像输出两次，日志未去重，只把 CRLF 规范为 LF。

| 设备 / 运行时 | 固件 | 会话 | 日志 |
| --- | --- | --- | --- |
| cardputer-adv / esp32sim | base | `d2e055f6638e44a89e863b6a942393b7` | `evidence/adv-base.log` |
| cardputer-adv / esp32sim | PR | `61d25c27dafa46efa9db2e1967b801ee` | `evidence/adv-fix.log` |
| cardputer-adv / esp32sim | PR + 预置高输出 | `f66458ce4cb649c1a7f14753507d717c` | `evidence/adv-pre-fix.log` |
| cardputer-adv / esp32sim | restore-only + 预置高输出 | `09004e24a28c474f96547c05cdd18c44` | `evidence/adv-pre-naive.log` |
| cardputer / esp32sim | base | `a22ac505e89e4db2942895fad0035b0e` | `evidence/cp-base.log` |
| cardputer / esp32sim | PR | `0ecaea6bc0d0473c8830c5622e25b6ef` | `evidence/cp-fix.log` |
| papermono / qemu | base | `e6dda0a5fcb742328c580558a5364125` | `evidence/pm-base.log` |
| papermono / qemu | PR | `6facd1cbbbc64c2ba3ff077e1f6c2f0c` | `evidence/pm-fix.log` |
| papermono / qemu | PR + 预置高输出 | `90152da9579a45a28517cb270b9d288a` | `evidence/pm-pre-fix.log` |
| papermono / qemu | restore-only + 预置高输出 | `178f94351fd6444eafeda64e5f9a8b55` | `evidence/pm-pre-naive.log` |

## 结果

### 冷启动，`M5.begin()` 之后

| 板卡（运行时） | 构建 | EN46 | OUT46 | OD | IE | PD | IN46 |
| --- | --- | --- | --- | --- | --- | --- | --- |
| Cardputer ADV (esp32sim) | base | 1 | 1 | 0 | 1 | 0 | 1 |
| Cardputer ADV (esp32sim) | PR | 1 | 1 | 1 | 1 | 1 | 1 |
| Cardputer (esp32sim) | base | 1 | 1 | 0 | 1 | 0 | 1 |
| Cardputer (esp32sim) | PR | 1 | 1 | 1 | 1 | 1 | 1 |
| PaperMono (qemu) | base | 1 | 1 | 0 | 1 | 0 | 1 |
| PaperMono (qemu) | PR | 1 | 1 | 1 | 1 | 1 | 0 |

- 基线三块板 `M5.begin()` 后都是推挽高输出，与 #456 一致。
- PR 三块板都进入新分支：开漏 + 下拉 + 输入使能。qemu 后端的 PaperMono 读回 `IN46=0`，说明
  引脚已释放并被下拉；`esp32sim` 的 GPIO 模型按 `(out & enable) | (pulls & !enable)` 解析输入，
  不建模 `PAD_DRIVER`，所以 Cardputer / Cardputer ADV 仍读 `IN46=1`——这是模型边界，不是 PR 的
  行为差异。
- 冷启动 PaperMono 在 `M5.begin()` 前的 `IO_MUX_GPIO46=0x00000a80`（`FUN_PD=1`），支持代码注释
  里“下拉是 GPIO46 复位默认值”的说法（仅该模型上的观察）。

### 预置推挽高输出（saved state 已为高输出），`M5.begin()` 之后

| 板卡（运行时） | 构建 | EN46 | OUT46 | OD | IE | PD | IN46 |
| --- | --- | --- | --- | --- | --- | --- | --- |
| Cardputer ADV (esp32sim) | PR | 1 | 1 | 1 | 1 | 1 | 1 |
| Cardputer ADV (esp32sim) | restore-only | 1 | 1 | 0 | 1 | 0 | 1 |
| PaperMono (qemu) | PR | 1 | 1 | 1 | 1 | 1 | 0 |
| PaperMono (qemu) | restore-only | 1 | 1 | 0 | 1 | 0 | 1 |

- PR 版本无条件把引脚配置为下拉输入，不受 saved state 影响。
- restore-only 版本把“高输出”原样恢复，正是 PR 描述的失败模式。
- `esp32sim` 上两者都读 `IN46=1`，只能看到 pinmux 配置差异；qemu 后端能看到 PR 释放、
  restore-only 不释放。

### 结论

- 改动方向、覆盖面和实现与 #456 根因一致，未发现阻塞问题。
- `input_pulldown` 的取舍比简单扩充 restore 列表更稳健，对照实验支持 PR 的设计说明。
- 唯一需要在合并时知情的是：释放依赖 M5GFX `pinMode` 的开漏语义，`GPIO_ENABLE1` 仍是 1；
  用该寄存器做验证会误判。

## 影响面、风险与回滚

- 影响面：仅 ESP32-S3、自动探测路径（`gpio46_hold=true`）且板卡为 Cardputer / Cardputer ADV /
  PaperMono 时，`M5.begin()` 末尾多一次 GPIO46 配置。不改变公共 API，不触碰其他板卡。
- 风险：
  - 若应用在 `M5.begin()` 前把 GPIO46 用作推挽输出，本 PR 会覆盖为下拉输入；这三块板上该引脚
    是麦克风数据，属于预期用途。
  - 释放依赖开漏语义，若未来 M5GFX 改变 `pinMode` 的非 output 行为，需要重新检查。
- 回滚：撤销 `src/M5Unified.hpp:442-446` 的三个 case 与相关注释即可。

## 未覆盖

- `hardware validation`：`NOT RUN`。本机测试中心没有这三块实机。
- 常量 PCM 症状（ESP32 输出与 ES8311/PDM 数据线对驱）：`NOT RUN`。两个运行时都不建模对驱。
- 麦克风音频回环：`NOT RUN`。`esp32sim` 不支持 `audio.inject`；`M5.Mic.record()` 的样本全 0，
  不能作为音频正确的证据。
- `esp_restart()` 后寄存器保留的硬件前提：`NOT RUN`，用 begin 前主动置高构造等价 saved state。
- 其他 GPIO46 板卡（CoreS3 / StampS3 / StopWatch / 电源保持板）未执行运行时回归：代码路径未改动。
- ESP-IDF 本地构建未跑（CI 已通过 5.2.6 / 5.3 / 6.1）。

## 复现方式

```bash
# 构建（四次构建共用）
arduino-cli compile --fqbn esp32:esp32:m5stack_cardputer \
  --library <M5Unified-checkout> --library <M5GFX-0.3.0-checkout> \
  --output-dir <out-dir> code/m5u457

# 变体：把 --library 换成 PR head / base / base+patches/0002

# 运行：把 merged BIN 上传为 artifact，创建 firmware（kind=merged）与会话，
# 设备分别取 cardputer-adv、cardputer、papermono；读取串口里的 M5U457 行。
```

patch 可对 base `24a35357b16809fff83b14a2d0a83a3bdd702ac4` 应用：

```bash
git apply --check patches/0001-pr457-release-gpio46.diff
git apply --check patches/0002-comparison-restore-only.diff
```

`patches/0002` 只是评审对照用的变体，不是建议提交的修复。
