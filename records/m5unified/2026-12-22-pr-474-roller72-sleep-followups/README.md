# M5Unified #474 M5Roller72 睡眠、充电与传感器恢复跟进复核

- 日期：`2026-12-22`
- 结果：`PARTIAL`（code-level verification + host-level build；无 Roller72 实机或虚拟设备 profile，运行时行为 NOT RUN）
- 工作类型：`pr_review`
- 问题来源：https://github.com/m5stack/M5Unified/pull/474（作者 `ainyan03`，英文，复核开始时 OPEN、0 条评论/0 条 review）
- 源码版本：`m5stack/M5Unified` base `c158d101641be815d1552ec26d59ac6b0a11d883`（#470 合入后的 develop），PR head `8a7b28cdf734318b15c478313cd61ce49aea64b9`
- 关联：https://github.com/m5stack/M5Unified/pull/470 与 https://github.com/m5stack/M5GFX/pull/471（Roller72 板级/显示支持）
- 环境：macOS arm64；`arduino-cli 1.6.0`，Arduino-ESP32 `3.3.13`，配套 M5GFX `33fecf6`（已合入 #471）；本机 Device Service 实时列表 45 个 profile（44 个可创建），其中无 `roller72`

## 结论

未发现阻塞问题。PR 覆盖了 #470 后续约定项，并与 2026-12-21 原理图确认结果一致：

- `RTC_NOINIT_ATTR` 双字（值 + 掩码）保存睡眠保持标记，避免普通复位丢失标记，同时用互补校验避免上电随机值被误信；唤醒释放后会清零标记。
- NCHRG（G16）改为内部上拉；`getBatteryVoltage()` 直接取 INA226 `VBUS`（电池侧）；睡眠时仅在“充电使能且正在充电”时保持 G47/G17 高，否则拉低，并在 `Power_Class.hpp` 明确记录了充电中拔 USB 的电池漏电边界。
- INA226/BMI270 I2C 掉电失败改为告警后继续睡眠，唤醒/GPIO 保持失败仍走 cancel 回滚；0x41 电机侧 INA226 唤醒时恢复连续模式；非深度睡眠复位和 `lightSleep()` 的 EXT0 清理覆盖原先的遗留路径。
- `BMI270_Class::setMotionInterrupt(false)` 恢复使能前保存的 INT1 输出使能与数据中断映射，`begin()` 清理保存状态；`INA226_Class::beginCompatible()` 在写寄存器前校验配置与四舍五入后的 15 位 CAL 范围。

**非阻塞观察**：`INA226_Class::_configure()` 的 verify 分支在 CONFIG/CAL 写入后的回读失败时返回 false，但硬件寄存器可能已被部分更新，而 `_cur_lsb`/`_shunt_res` 保持旧值；`Power_Class::begin()` 又忽略 `beginCompatible()` 返回值并继续使用 `Ina226`。正常硬件耗时下概率很低，但可在失败时恢复旧 CONFIG/CAL 或至少记录返回失败。

## 关键证据

- 构建：`evidence/build.txt`。使用 PR head + M5GFX `33fecf6` 构建 ESP32-S3（545123 B / 41%）、ESP32-C3（428060 B / 32%）、ESP32（507814 B / 38%）均通过，0 warning/error。
- 源码一致性：`evidence/source-check.txt`，`check_inl_sources.py` 输出 `39 files included directly, 40 reachable, 40 *.inl under src; OK`。
- 设备列表：`evidence/device-profiles.txt`，实时列表 `total=45 creatable=44 roller72=0`，无 Roller72 profile。
- 代码位置：`src/utility/Power_Class.inl:391-405,1235-1270,2530-2577,2604-2645,3214-3223,3842-3845`；`src/utility/imu/BMI270_Class.inl:51-53,118-166`；`src/utility/power/INA226_Class.inl:52-84`。

## 文件

- `report.md`：完整报告
- `run.json`：结构化记录
- `evidence/`：构建、源码一致性、设备列表证据
- `code/m5u474.ino`：本机最小编译探针

## 未覆盖项

- `hardware validation`：NOT RUN。未做任何 Roller72 实机测试；睡眠电流、充电保持/断电策略、BtnB 唤醒、0x41 INA226 唤醒状态、BMI270 motion wake、`lightSleep()` → `deepSleep(us, false)` 的真实时序均未测量。
- `virtual-device validation`：NOT RUN。Device Service 实时列表无 Roller72 profile，无法导入固件/创建会话做运行时验证。
- `Power_Class.begin()` 中 0x41 INA226 恢复写入的返回值未检查；芯片在部分 I2C 异常后的状态和恢复行为未运行验证。
- 充电中拔 USB 的电池漏电边界仅有原理图与文档一致性核对，无实测电流数据。

## 已发布回复

- <https://github.com/m5stack/M5Unified/pull/474#issuecomment-7930277292>
  （1 条英文评论，与条目语言一致；PR 仍 OPEN，未 close、未 push、未改他人仓库）
- 公开记录 permalink：<https://github.com/m5agent/agent-work-logs/blob/c45edf4275d0b4339c889443a380c5bbf6dab855/records/m5unified/2026-12-22-pr-474-roller72-sleep-followups/README.md>
