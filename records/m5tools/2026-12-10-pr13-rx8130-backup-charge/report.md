# M5Tools #13 复核报告：RX8130 备份电池充电默认开启

## 1. 背景与现象

- 条目：<https://github.com/m5stack/M5Tools/pull/13>，作者 weekroom，英文。
- 标题/正文主张：RX8130 RTC 在上电初始化时默认打开备份电池充电，导致不可充电的 CR2032
  被充电，电源指示灯闪烁。
- 改动：`src/src.ino` 新增 `disableRtcBackupCharge()`（40 行，仅在
  `M5TOOLS_TARGET_ESP32C5` 下编译），在 `M5.begin()` 之后调用；读 0x1F、清 CHGEN、
  置 INIEN、读回校验，失败仅打日志。
- 复核时 PR 为 OPEN、`MERGEABLE/CLEAN`，0 条评论、0 条 review，无 CI（仓库只有
  wecom 转发 workflow）。

## 2. 假设与根因

### 2.1 寄存器语义（已核对数据手册）

RX8130CE 地址 0x1F 是 Control Register 1：bit5 = CHGEN，bit4 = INIEN。数据手册写明 CHGEN
只对**可充电**备份电池置 1；一次电池应保持 0，且 INIEN=1 + CHGEN=0 才是「自动切换 + 不充电」。
因此：

- `0x1F = 0x30`：切换 + 充电（可充电电池）
- `0x1F = 0x10`：切换 + 不充电（一次电池）

### 2.2 固定依赖确实会写 0x30

M5Tools `platformio.ini` 固定 M5Unified `97d5fa09`（2026-08-18）。该版本
`RX8130_Class::begin()` 直接 `bitOn(0x1F, 0x30)`，随后写 0x30/0x1E。ToughC5 的
`M5.begin(cfg)` 默认 `internal_rtc = true`，会在 `In_I2C` 上初始化 RX8130（0x32），
所以每次启动都会把 CHGEN 置 1。

ToughC5 官方规格写明 RTC 电池为 CR2032（3V、220mAh、20×3.2mm），是一次电池。根因成立：
库对所有 RX8130 板统一打开备份充电，而 ToughC5 的 VBAT 是一次电池。

### 2.3 PR 的修复是否正确

- 读 0x1F 后执行 `ctrl1 = (ctrl1 | 0x10) & ~0x20`：保留 INIEN 和 SMP_TSEL1/0、RSVSEL、
  BFVSEL，清 CHGEN。与数据手册的一次电池配置一致。
- 写后读回，仅校验 CHGEN 为 0；失败打 `ESP_LOGE` 并继续启动。
- 调用点在 `M5.begin()` 之后，能覆盖库的初始化写入；此后应用只通过 `M5.Rtc` 写时间寄存器
  （0x10–0x16），不会再把 CHGEN 置回 1。
- 结论：功能上正确，没有发现阻塞性缺陷。

### 2.4 但这不是新问题：上游已修复

M5Unified PR #418（ainyan03）2026-10-23 合并，标题「RX8130: do not charge the RTC backup
on boards with a primary cell」：

- 把 CHGEN 变成 `RX8130_Class` 构造参数 `backup_charge`，默认 false；
- `begin()` 显式清 CHGEN（因为该位由 VBAT 保持，旧固件可能已经置上）；
- ToughC5 使用默认值，注释 `VBAT: CR2032 primary cell, never charged`；
- Tab5（1kΩ 超级电容）、StamPLC（可充电电池）、StopWatch（10µF）、PaperMono（1µF）
  继续充电，保持原行为；
- 作者实测 ToughC5 启动后 0x1F 从 0x30 变 0x10。

该修复进入 M5Unified 0.2.28（tag 2026-10-25），0.2.29 / 0.3.x 均包含。M5Tools 固定的
`97d5fa09` 早于它；`platformio.ini` 注释本来就写着「対応するリリースが出たらバージョン
指定へ差し替える」（有对应 release 后改用版本号）。

## 3. 改动范围、兼容性与影响面

- PR 只改 `src/src.ino`，C5 专用；Core2/Tough 编译不受影响。
- 若合并后仍固定旧 M5Unified：ToughC5 每次启动写一次 0x10，行为正确；应用层多维护一份
  寄存器策略。
- 若之后升级 M5Unified：该函数变成读 0x10 写 0x10 的 no-op，不会破坏行为，但属于死代码；
  且它会在应用层覆盖库的板级策略（目前仅 ToughC5 走 C5 分支，影响面限于该板）。
- 回滚方式：删除该函数与调用即可；RX8130 的 CHGEN 是 VBAT 保持位，回滚后下一次
  `M5.begin()` 会重新写 0x30。

## 4. 构建环境与命令

- macOS arm64；PlatformIO Core 6.2.0（新建 Python 3.13 venv）；
- pioarduino platform `55.03.37`（`platformio.ini` 固定）；
- 无 ToughC5 实机，无 C5 虚拟设备。

命令：

```bash
# PR head，固定依赖（M5Unified 0.2.20+sha.97d5fa0）
pio run -e m5tools_tough_c5

# PR head，lib_deps 改为 m5stack/M5Unified@^0.2.28（解析到 0.2.29）
pio run -e m5tools_tough_c5
pio run -e m5tools_core2_tough

# master 原始 src.ino（去掉本 PR 的 40 行），同样用 ^0.2.28
pio run -e m5tools_tough_c5
```

结果：

| 构建 | 依赖 | 结果 | 备注 |
| --- | --- | --- | --- |
| PR head | M5Unified 0.2.20+sha.97d5fa0 | SUCCESS | Flash 63.8% / RAM 17.4% |
| PR head | M5Unified 0.2.29 | SUCCESS | 两个 env 都过 |
| master（无本 PR） | M5Unified 0.2.29 | SUCCESS | 证明升级后这 40 行可删 |

原始构建日志在 `evidence/build-*.log`。

## 5. 执行过程与证据

1. `gh pr view 13` / `gh pr diff 13`：确认状态、作者、diff 范围、无评论。
2. 读固定版 M5Unified 的 `RX8130_Class::begin()`，确认 `bitOn(0x1F, 0x30)`。
3. 对照 RX8130CE 数据手册 0x1F 位定义与 CHGEN 语义。
4. 对照 ToughC5 官方规格（CR2032）。
5. 检索 M5Unified 仓库，发现已合并的 #418，并确认 0.2.28 的 `RTC_Class.inl` 对 ToughC5
   使用 `backup_charge=false`。
6. 本机构建：PR head 固定依赖通过；升级到 0.2.29 后 c5/core2 通过；去掉 PR 的 40 行后
   c5 仍通过。
7. 检查 `git apply --check`：PR 差分可在 base `2d9b8b2` 上应用。

## 6. 未覆盖项、风险与回滚

- **LED 闪烁未复现**：无 ToughC5 实机，无法确认现象与 CHGEN 的直接因果关系；本报告只确认
  寄存器会被置为充电态，以及修复后的一次电池配置正确。
- **未在实机读 0x1F**：设备测试中心当前无 ToughC5；`0x30 → 0x10` 的实机读数引自 #418 作者，
  不是本次测量。
- **未做虚拟设备验证**：本机 Device Service 45 个 profile 无 C5；esp32sim 设备目录无 C5
  机型，也没有 ToughC5 板级模型。
- **未验证升级后的运行时**：只证明能编译，未烧录运行。
- **BOM 疑点**：公开原理图/BOM 摘录 `BAT1 = C80909/MS621FE-FL11E` 是可充电的 5.5mAh 电池，
  与官方 CR2032 规格和 #418 的描述不一致；若量产中存在可充电备份电池批次，应把充电策略
  放在板级（M5Unified）而不是应用里写死。
- 回滚：删除 PR 的两处改动即可；不影响其它板。
