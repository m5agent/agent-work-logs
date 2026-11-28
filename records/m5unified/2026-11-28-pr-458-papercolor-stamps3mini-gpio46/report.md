# M5Unified #458 评审报告：PaperColor 释放 GPIO46、StampS3Mini 恢复 GPIO46

## 背景

- 来源：https://github.com/m5stack/M5Unified/pull/458 ，作者 `ainyan03`；是
  [#457](https://github.com/m5stack/M5Unified/pull/457)（Cardputer / Cardputer ADV / PaperMono）
  的后续，处理另外两块 ESP32-S3 板卡上 `M5.begin()` 结束后 GPIO46 仍被驱动的问题。
- 基线 `c280c6471e46259617371e767a8d36ae4cb98780` 已包含 #457 的合并；PR head
  `014beb27675dd632303e316a64ede1cf8d93d413`，单 commit，只改 `src/M5Unified.hpp` 与
  `src/M5Unified.inl`。
- PaperColor：GPIO46 是 AW8737A 的 `/SHDN`（高有效，板上有下拉），`M5Unified.inl` 里本来就把
  GPIO46 命名为 `spk_en_pin`。`M5.begin()` 在板卡未知前把 GPIO46 拉高做电源保持探测，探测到
  PaperColor 后没有释放，导致扬声器未启动时功放使能仍为高。
- StampS3Mini：`_default_fallback_board()` 在 ESP32-S3 `get_pkg_ver()==1`（LGA56）时返回
  `board_M5StampS3Mini`。此前该板不在 GPIO46 恢复列表里，未被探测到的 LGA56 板会保留探测时
  拉高的输出。

## PR 改动

`src/M5Unified.hpp`：

- `:436-437` 在 `gpio46_backup.restore()` 分支新增 `case board_t::board_M5StampS3Mini`，与
  StampS3 / StampS3Bat 相同，恢复 `M5.begin()` 之前的状态。
- `:448-449` 在 `input_pulldown` 释放分支新增 `case board_t::board_M5PaperColor`。
- 两处注释同步说明 Speaker 使能脚也属于“释放”类别。

`src/M5Unified.inl`（`_speaker_enabled_cb_papercolor`，`:701-745`）：

- `:710` 把 `codec_en_pin` / `spk_en_pin` 的操作放进 `spk_cfg.pin_bck == GPIO_NUM_40`（板载
  ES8311 + AW8737A 配置）判断内；使用其它 I2S 配置时不再改这两个脚。
- `:723-737` 先写电平（`gpio_hi` / `gpio_lo`）再 `pinMode(output)`。原因写在注释里：GPIO46 被
  释放后输出锁存仍是高，先切输出会让功放瞬时使能。

作者在正文中明确声明一个行为变化：使用自己的 I2S 驱动、绕过 `M5.Speaker` 播放的应用需要自行
把 GPIO46 拉高。

## 代码审查

### 覆盖范围

`GPIO_NUM_46` 在 M5Unified 中的全部用途：

| 位置 | 用途 | 本 PR 处理 |
| --- | --- | --- |
| `M5Unified.inl:294-297` | Dial / Capsule / AirQ / DinMeter 电源保持 | 不变，仍走 `default` |
| `M5Unified.inl:709` | PaperColor 功放使能 | 新增释放分支 |
| `M5Unified.inl:2208` | PaperMono PDM 麦克风数据 | #457 已覆盖 |
| `M5Unified.inl:2250` | Cardputer PDM 麦克风数据 | #457 已覆盖 |
| `M5Unified.inl:2258` | Cardputer ADV ES8311 ASDOUT | #457 已覆盖 |
| M5GFX StopWatch QSPI io2 | 显示总线 | 不在 switch 内，保持原状 |

`M5Unified.inl:1568` 确认 LGA56 的缺省板是 StampS3Mini；`pkg_ver` 为 0 的 QFN56 缺省板是
StampS3，而 StampS3 本来就在恢复列表里。使用 GPIO46 作电源保持的 Dial / Capsule / DinMeter /
AirQ 都是有正探测的 QFN56 板，不会落到这个缺省分支。

switch 的条件是 `gpio46_hold ? board : board_unknown`（`M5Unified.hpp:427`）。自动探测路径下
`gpio46_hold` 为 true，因此新增的 Mini case 不只覆盖“未探测到的 LGA56 回退”，也覆盖正常探测到
的 StampS3Mini。固定 `BOARD_ID` 的非电源保持板不会执行探测前的拉高（`gpio46_hold=false`），
也就不会进入这个 switch，无需处理。

### 释放语义

M5GFX 0.3.0 的 `pinMode(input_pulldown)` 对非 output 模式会置 `FUN_IE`、`FUN_PD`、开漏
（`PAD_DRIVER=1`）、把输出数据置高，并保留 `GPIO_ENABLE1` 置位。因此 PR 执行后 GPIO46 的特征是
`EN=1, OUT=1, OD=1, IE=1, PD=1`，pad 为高阻并由下拉决定电平。PaperColor 的虚拟设备读回
`IN46=0`，与“功放使能未被驱动”一致。

### 输出锁存与顺序

释放后 `OUT46` 仍为 1。PR 在同一会话里重放了旧回调的第一步
（`pinMode(GPIO_NUM_46, output)`）：`IN46` 立刻从 0 变 1，说明旧顺序确实会先把 `/SHDN` 拉高再
拉低。新顺序先写低再切输出，最终状态为低。回调内部的确切瞬态没有采样，只验证了“旧顺序会驱动
高、新顺序不会主动驱动高”这一寄存器层事实。

另外，M5GFX 的 `pin_backup_t::restore()`（`src/lgfx/v1/platforms/esp32/common.inl:751-790`）本身
也是“先停止驱动、再恢复 pad、最后按保存值重新使能”，与本 PR 的顺序修正一致。

### 回退板与封装

- `_default_fallback_board()`（`M5Unified.inl:1533-1570`）在 S3 上按 `get_pkg_ver()` 选择：
  `1` → StampS3Mini，否则 StampS3。两者现在都在恢复列表里。
- 未探测到的 LGA56 板：`M5.begin()` 先备份、再拉高、探测失败后回退 Mini、最后 `restore()`，
  回到 `M5.begin()` 之前的状态。
- 未探测到的 QFN56 板：回退 StampS3，同样 `restore()`；这是 #457 之前就存在的行为。
- 恢复的是“保存值”，不是复位默认值。如果上一次运行（旧固件或应用）在软件复位后留下高输出，
  `restore()` 会原样恢复。这是 StampS3 / StampS3Bat 的既有语义；本次未执行 `esp_restart()`，
  也没有验证该场景。

### 边界与兼容性

- `M5.Speaker.end()` 在 PaperColor 上只对 `pin_bck==40` 的配置操作 GPIO45/46。若应用在
  `Speaker.begin()` 之后修改 `pin_bck` 再调用 `end()`，这两个脚不会被拉低；这是作者在正文中
  声明的行为变化，属于非典型用法，本次未做运行时覆盖。
- 自己驱动 I2S 的应用需要自行拉高 GPIO46，已在 PR 正文声明。
- 只影响 ESP32-S3 编译单元；公共 API 不变。

## 构建

| 变体 | 库 | merged BIN SHA256 |
| --- | --- | --- |
| PaperColor base | base | `455c436c5671b353ce6ce145107222216544691ca7eee9d2936873583461c691` |
| PaperColor PR | PR head | `09cfbe525a7f24b9ddfac060d5545aa4b5f5a89ae0026bec628db49408f040b7` |
| Mini 回退 base | base | `041c1485ac8cfeb2718faf4c6774db04d660223508de52e2c84aa982d95510bb` |
| Mini 回退 PR | PR head | `33d7e35674b76ff9d5bd1faf1d6fbc137bdfd5a9ba3e75be499b0d3e152b1111` |
| 顺序对照 PR | PR head | `4aedf4f7065bbb0d022d529fc812e862483b54bd6b81d269eb59f870284d1ee8` |
| StackChan 恢复对照 PR | PR head | `afb007b7f31bead1e3c9c2e72f9d726512ece60627e00fb09bd9da1e755e65d6` |

- `arduino-cli 1.6.0`，Arduino-ESP32 `3.3.13`，M5GFX `0.3.0`（`28d47949bdc84f30881623476f555398e2194313`）。
- FQBN：`esp32:esp32:m5stack_stamp_s3:FlashSize=16M,PartitionScheme=app3M_fat9M_16MB,PSRAM=opi`
  （PaperColor / Mini / 顺序对照）；StackChan 对照改用 `PSRAM=disabled`，避免模型没有 OPI PSRAM
  导致的启动日志噪声。
- 所有构建 0 warning；评审时 PR CI 37/37 SUCCESS（ESP-IDF 5.2.6 / 5.3 / 6.1，Arduino-ESP32
  3.0.7 / 3.2.1 / 3.3.13 / 4.0.0 等目标）。

## 执行

本机 Device Service，`papercolor` 与 `stackchan` 都用 `qemu` 运行时。串口里读取
`GPIO_ENABLE1`、`GPIO_OUT1`、`GPIO_IN1`、`GPIO_PIN46`、`IO_MUX_GPIO46`。

| 角色 | 固件 | 会话 |
| --- | --- | --- |
| papercolor base | PaperColor base | `c9be9016fd9a4db287653e40b62bbbec` |
| papercolor PR | PaperColor PR | `de0ead084f874c5bbfdd77ce8f7d3d10` |
| mini fallback base | Mini base | `84f276adf51f4dc0b2bd61452527f860` |
| mini fallback PR | Mini PR | `bc400009de5449189c44c63022dade54` |
| order control | PR head + 重放旧顺序 | `55b4babf84a44b5988a04d8a71d23901` |
| stackchan restore | PR head | `2fc3b5a20e8a476897e84d3ca7cb6ec6` |

`board` 字段是 `M5.getBoard()`；PaperColor 为 28，StackChan 为 27，强制回退后为 155
（StampS3Mini）。

### PaperColor：`M5.begin()` / Speaker 状态

| 阶段 | base | PR |
| --- | --- | --- |
| `M5.begin()` 后 | EN=1 OUT=1 IN=1 OD=0 PD=0 | EN=1 OUT=1 IN=0 OD=1 PD=1 |
| `Speaker.end()`（未播放过） | EN=1 OUT=0 IN=0 OD=0 PD=0 | EN=1 OUT=0 IN=0 OD=0 PD=0 |
| `Speaker.begin()` | EN=1 OUT=1 IN=1 OD=0 | EN=1 OUT=1 IN=1 OD=0 |
| `Speaker.tone(440, 200)` | EN=1 OUT=1 IN=1 OD=0 | EN=1 OUT=1 IN=1 OD=0 |

- base 在 `M5.begin()` 后是推挽高输出（功放使能被驱动），复现了 PR 描述的现象。
- PR 后是开漏 + 下拉的高阻释放，`IN46=0`；输出锁存仍为高（`OUT=1`）。
- 两条路径下 `Speaker.end()` 最终都把脚拉低，`Speaker.begin()` / `tone()` 都会拉高。

### PaperColor：重放旧回调顺序（PR 构建）

| 阶段 | EN | OUT | IN | OD |
| --- | --- | --- | --- | --- |
| `M5.begin()` 后 | 1 | 1 | 0 | 1 |
| 旧顺序第一步：`pinMode(46, output)` | 1 | 1 | 1 | 0 |
| 旧顺序第二步：`gpio_lo(46)` | 1 | 0 | 0 | 0 |

说明旧顺序确实会在释放脚上先产生一个高电平窗口；新顺序先写低再切输出，不会主动拉高。

### StampS3Mini：强制回退路径（运行时）

通过 M5GFX 的 `M5GFX_AUTODETECT_TEST_FAIL_SETUP_BOARDS=board_M5PaperColor` 让真实板探测失败，
再设 `cfg.fallback_board = board_M5StampS3Mini`，构造“未探测到的 ESP32-S3 → StampS3Mini”路径；
`M5.begin()` 前把 GPIO46 预置为 input-pull-up 作为可区分的保存状态。

| 阶段 | base | PR |
| --- | --- | --- |
| `M5.begin()` 前 | EN=1 OUT=1 IN=1 OD=1 PU=1 PD=0 | 同左 |
| `M5.begin()` 后 | EN=1 OUT=1 IN=1 OD=0 PU=0 PD=0 | EN=1 OUT=1 IN=1 OD=1 PU=1 PD=0 |
| `M5.getBoard()` | 155（StampS3Mini） | 155（StampS3Mini） |

- base 没有 Mini case，保留探测时的推挽高输出。
- PR 精确恢复到 `M5.begin()` 前的上拉输入状态。

### StackChan：`restore()` 分支对照（运行时）

StackChan 本来就在恢复列表里，用同一个 `restore()` 分支做正常自动探测路径的对照；`M5.begin()`
前预置 input-pull-up：

| 阶段 | EN | OUT | IN | OD | IE | PD | PU |
| --- | --- | --- | --- | --- | --- | --- | --- |
| `M5.begin()` 前 | 1 | 1 | 1 | 1 | 1 | 0 | 1 |
| `M5.begin()` 后 | 1 | 1 | 1 | 1 | 1 | 0 | 1 |

前后完全一致，说明 `restore()` 在正常的“探测成功”路径上也会把探测时的拉高撤销，而不只是
回退路径可用。

## 结论

- 两处改动都与问题根因一致：PaperColor 在 `M5.begin()` 后释放 GPIO46（读回低），Speaker 使能
  时机保持不变；StampS3Mini 在探测/回退后恢复 GPIO46 的保存状态。
- 先写电平再切输出的顺序修正有寄存器层证据支持：释放后锁存为高，旧顺序会先拉高。
- 未发现阻塞问题。

## 未覆盖

- `hardware validation`：**NOT RUN**。本机测试中心没有 PaperColor / StampS3Mini 实机；功放
  声学、ES8311 配置和 100 kΩ 下拉的电气行为都未测。
- 真实 StampS3Mini / LGA56 封装探测：**NOT RUN**。板卡身份是强制回退构造的，不是实际 LGA56
  模块；不能据此声称真实封装的探测路径已验证。
- 回调内部的确切瞬态：**NOT RUN**，只做了旧顺序的寄存器层重放。
- 软件复位后保存值为高输出的场景：**NOT RUN**；`restore()` 会原样恢复，这是既有语义。
- 其它 GPIO46 板卡（CoreS3 / StampS3 / StopWatch / 电源保持板）的运行时回归：**NOT RUN**，
  代码路径未改动。
- 使用自定义 `pin_bck` 时 `Speaker.end()` 不再操作 GPIO45/46 的场景：**NOT RUN**。
- 本地 ESP-IDF 组件构建：**NOT RUN**（由 PR CI 覆盖）。

## 影响面、风险与回滚

- 影响面：仅 ESP32-S3；PaperColor 自动探测路径多一次 GPIO46 释放；StampS3Mini 从“保留高输出”
  变为“恢复保存值”；PaperColor Speaker 回调的引脚操作被限制在板载配置并在切输出前写电平。
- 风险：
  - PaperColor 上绕过 `M5.Speaker`、自建 I2S 的应用需要自行拉高 GPIO46。
  - 释放依赖 M5GFX `pinMode` 的开漏语义；若未来 M5GFX 改动非 output 模式的行为，需要复查。
- 回滚：撤销 `M5Unified.hpp` 的两个 case 与注释，以及 `M5Unified.inl` 的 `pin_bck` 判断和
  电平/输出顺序调整即可；无数据或持久化状态变更。
