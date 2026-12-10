# M5Tools #13：ToughC5 的 RX8130 备份电池充电默认开启（代码级复核与上游修复对照）

- 日期：`2026-12-10`
- 结果：`REVIEW`（code-level verification + 构建验证；hardware / virtual-device `NOT RUN`）
- 工作类型：`pr_review`
- 条目：[m5stack/M5Tools#13](https://github.com/m5stack/M5Tools/pull/13)，作者 weekroom，英文，OPEN，
  复核时 0 条评论、0 条 review
- 源码：PR head `d93990d8aa4c2ba09716ad03348347bfc4d6c382`，base `master`
  `2d9b8b2edcfe554c36b930f682140fe2c033c468`；diff 仅 `src/src.ino` `+40/-0`
- 环境：macOS arm64 构建；PlatformIO Core 6.2.0（Python 3.13）；
  pioarduino `55.03.37`；无 ToughC5 实机

## 结论

1. **问题成立，但根因在 M5Unified，不在应用层。** M5Tools `platformio.ini` 固定的是 M5Unified
   `97d5fa09`（2026-08-18）。该版本的 `RX8130_Class::begin()` 执行 `bitOn(0x1F, 0x30)`，
   即把 Control Register 1 的 INIEN（bit4）和 CHGEN（bit5）都置 1。RX8130CE 数据手册规定
   CHGEN=1 才允许给 VBAT 上的**可充电**备份电池充电；一次电池必须 CHGEN=0，此时
   INIEN=1 + CHGEN=0 才是「电源自动切换 + 不充电」。M5Stack ToughC5 官方规格写明 RTC 电池是
   CR2032（3V、220mAh、20×3.2mm），属一次电池，所以固定版本每次 `M5.begin()` 都会打开
   对一次电池的充电。
2. **PR 的位操作正确。** `(ctrl1 | 0x10) & ~0x20` 保留 INIEN、清除 CHGEN，且读-改-写保留
   SMP_TSEL1/0、RSVSEL、BFVSEL，读回校验只验 CHGEN。执行后 0x1F 由 `0x30` 变 `0x10`，
   与数据手册的一次电池配置一致；调用点在 `M5.begin()` 之后，能覆盖库的写入。
3. **上游已有同样修复，且早于本 PR。** M5Unified PR #418「RX8130: do not charge the RTC
   backup on boards with a primary cell」（ainyan03，2026-10-23 合并）把 CHGEN 改成
   `RX8130_Class` 构造参数 `backup_charge`（默认 false），并在 `begin()` 里显式清 CHGEN；
   `RTC_Class` 对 ToughC5 用默认值（注释 `VBAT: CR2032 primary cell, never charged`），
   对 Tab5 / StamPLC / StopWatch / PaperMono 仍保持充电。该修复已进入 M5Unified 0.2.28
   （tag 2026-10-25）。M5Tools 固定的 `97d5fa09` 早于此修复，而 `platformio.ini` 的注释本身
   就写着「対応するリリースが出たらバージョン指定へ差し替える」。
4. **建议：升级依赖，不在应用里复制库的策略。** 本机实测把 `lib_deps` 改为
   `m5stack/M5Unified@^0.2.28`（解析到 0.2.29）后，`m5tools_tough_c5` 与
   `m5tools_core2_tough` 都构建通过；把本 PR 的 40 行删掉、用 master 原始 `src.ino` 配 0.2.29
   构建 `m5tools_tough_c5` 也通过。若短期内不能动 pin，本 PR 可作为过渡保护合并，但升级后
   它就是死代码，并且会在应用层悄悄覆盖库对全部 C5 板的充电策略。
5. **未复现 LED 闪烁**，也没有在实机上读 0x1F；`0x30 → 0x10` 的实机测量来自 #418 作者，
   不是本次结论。

- 已发布回复：<https://github.com/m5stack/M5Tools/pull/13#issuecomment-7580653797>（1 条，英文；PR 仍 OPEN，未 close、未 push、未改他人代码）。

## 关键证据

- `evidence/pr-meta.json`：PR 状态、作者、diff 范围、0 评论 0 review、`MERGEABLE/CLEAN`。
- `evidence/register-facts.txt`：固定版 M5Unified 的 `begin()`、0.2.28 的 `begin()` 与
  `RTC_Class` 的 ToughC5 分支原文。
- `evidence/datasheet-and-spec.txt`：RX8130CE 0x1F 位定义与 CHGEN 语义、ToughC5 官方
  CR2032 规格、原理图/BOM 摘录。
- `evidence/build-pr-pinned-c5.log`：PR head + 固定依赖，`m5tools_tough_c5` SUCCESS。
- `evidence/build-bump-pr-c5.log`、`evidence/build-bump-pr-core2.log`：PR head +
  M5Unified 0.2.29，两个 env 均 SUCCESS。
- `evidence/build-bump-base-c5.log`：master 原始代码（去掉本 PR）+ 0.2.29，
  `m5tools_tough_c5` SUCCESS。
- `patches/0001-pr13.patch`：PR head 差分，已在 base `2d9b8b2` 上 `git apply --check` 通过。

## 未覆盖项

- **hardware validation：`NOT RUN`。** 设备测试中心当前只有 matrix、corep4、sticks3、stopwatch
  和一个离线节点，没有 ToughC5；无法在实机读 0x1F、也无法复现电源灯闪烁。
- **virtual-device validation：`NOT RUN`。** 本机 Device Service 的 45 个 profile 中没有 C5
  机型；esp32sim 的设备目录（`devices/catalog.json`）没有 C5 机型，也没有 ToughC5 板级模型，
  无法运行该固件。
- **运行期验证：`NOT RUN`。** 只做了构建验证，没有烧录、没有观察启动后的 I2C 流量或 LED。
- **升级后的运行时：`NOT RUN`。** 只证明 0.2.29 能编译两个 env，未在 Core2/Tough/ToughC5
  实机跑过。
- **板级 BOM 疑点：`REVIEW`。** 公开原理图/BOM 摘录把 `BAT1` 标为
  `C80909/MS621FE-FL11E`（MS621FE 是可充电的 3V/5.5mAh 电池），而官方规格与 #418、
  PR 照片都是 20mm 的 CR2032。未能确认量产板实际贴装哪一种；若存在可充电备份电池的批次，
  充电策略应由板级定义而不是应用硬编码关闭。
