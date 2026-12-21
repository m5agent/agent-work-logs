# M5Unified #474 复核报告：Power/IMU Roller72 睡眠、充电与传感器恢复跟进

## 背景

- 来源：https://github.com/m5stack/M5Unified/pull/474 ，标题 *Power/IMU: fix Roller72 sleep, charge and sensor restore follow-ups*，作者 `ainyan03`，英文条目。
- 条目状态：OPEN；复核前 comments=0、reviews=0；`mergeable=MERGEABLE`，`mergeStateStatus=CLEAN`。
- Base：`c158d101641be815d1552ec26d59ac6b0a11d883`（#470 合并后的 develop）。
- PR head：`8a7b28cdf734318b15c478313cd61ce49aea64b9`（单提交）。
- 改动文件（5 个，+173/-28）：`src/utility/Power_Class.hpp`、`src/utility/Power_Class.inl`、`src/utility/imu/BMI270_Class.hpp`、`src/utility/imu/BMI270_Class.inl`、`src/utility/power/INA226_Class.inl`。
- 关联前置：M5Unified #470（已合入）与 M5GFX #471（已合入，`33fecf6` 为合并提交，PR head `330dfd8`）。

## 复核范围与发现

### 1. Roller72 睡眠保持标记

- `src/utility/Power_Class.inl:372-374` 改用 `RTC_NOINIT_ATTR` 保存 `roller72_sleep_state` 和 `roller72_sleep_state_inv`。
- `:393` 在释放前检查 `inv == ~state` 和 tag，`~1u` 保留充电位；`_roller72DeepSleep` 在 `esp_deep_sleep_start()` 前写入 tag|charge 及补码（`:2641-2642`），唤醒释放后清零两个字段（`:403-404`）。
- 结论：满足“非深度睡眠复位后仍保留 hold 标记”的目标；互补校验避免 RTC_NOINIT 上电内容未定义导致误释放。未发现阻塞问题。

### 2. Roller72 引脚、电压与睡眠充电策略

- `:1237-1238` 将 GPIO16（NCHRG）从 `input` 改为 `input_pullup`，与 2026-12-21 原理图确认（无外部上拉）一致。
- `:3842-3845` `getBatteryVoltage()` 返回 `Ina226.getBusVoltage() * 1000.0f`，不再减 shunt；原理图确认 INA226 U5 VBUS 接电池侧 `IN+`，改动正确；`getBatteryCurrent()` 的放电为正取反保持不变。
- `:2604` 计算 `charge = roller72_out_latch(GPIO_NUM_17) && (getChargeState() == charge_state_t::charging)`；`roller72_sleep_output()`（`:382-388`）仅在 `charge` 为真时保持 G47/G17 高，否则拉低，背光 G7 仍保持高电平（active-low 背光关闭）。
- `Power_Class.hpp:314-330` 已明确记录“充电中进睡眠后拔 USB 无法检测、电池会向 VSYS_5V 漏电”的硬件边界，与实现一致。
- 结论：未见代码级问题；实际睡眠电流与 rail 行为需实机测量。

### 3. 睡眠入口失败处理与传感器恢复

- `:434-445` `roller72_ina226_power_down()` 在写入 mode=power-down 成功但回读失败时置 `powered_down=true`，以便后续 cancel 仍能恢复。
- `:447-454` `roller72_ina226_restore()` 改为按 `powered_down` 判断，避免仅因 `read_ok` 丢失而漏恢复。
- `:2562-2577` INA226 0x40/0x41 与 BMI270 掉电准备失败只记录 `M5_LOGW` 并继续睡眠；`:2534-2542` 的 `cancel` 仍会在 EXT0/timer/GPIO hold 失败时恢复已供电传感器并 `Display.wakeup()`。
- `:1254-1264` 唤醒时读取 0x41 INA226 CONFIG，若 MODE 为 0 则改写为连续模式 0x07，保留其余位。
- `:497-505` `roller72_bmi270_restore()` 在恢复 PWR_CONF 后等待 1 ms，再恢复 PWR_CTRL/INT1_IO/INT_MAP。
- 结论：逻辑自洽，未发现阻塞问题；0x41 恢复写入返回值与 BMI270 实际寄存器回读未做运行时验证。

### 4. lightSleep EXT0 清理

- `:3214-3223` 仅在本次调用通过 EXT0 成功 arm（`pin_wakeup_enabled && !gpio_wakeup_used`）时，在 `esp_light_sleep_start()` 返回后禁用 `ESP_SLEEP_WAKEUP_EXT0`，并在 `SOC_RTCIO_INPUT_OUTPUT_SUPPORTED` 下对该 wpin 调用 `rtc_gpio_deinit()`。
- `begin()` 的 Roller72 分支同样在 `SOC_RTCIO_INPUT_OUTPUT_SUPPORTED` 下释放 GPIO5 的 RTC IO mux（`:1265-1269`），随后 `_begin()` 对 GPIO5 的 `pinMode(input)` 会重新配置数字输入。
- 结论：覆盖了 `lightSleep()` → `deepSleep(us, false)` 继承 EXT0 的路径；未发现阻塞问题。

### 5. BMI270 motion interrupt 保存/恢复

- `BMI270_Class.inl:51-53` 软复位后清 `_motion_interrupt_saved`、重置 `_int_pin_active_high=true`。
- `:123-148` 首次使能时保存 `INT1_IO_CTRL`/`INT_MAP_DATA`；重复使能不覆盖原始保存值。写 `INT1_IO_CTRL` 用读改写保留 bit2（开漏）等无关位。
- `:150-166` 关闭时按位恢复原始输出使能与 `INT_MAP_DATA` 低 4 位，保留 `setINTPinActiveLogic()` 当前设定的极性；仅在成功恢复后清保存标记。
- 结论：代码级逻辑正确；未发现阻塞问题。

### 6. INA226 `beginCompatible()` 校验

- `INA226_Class.inl:52-84` 校验 `shunt_res`、`max_expected_current` 为有限正数；计算 calibration；按 0.5 四舍五入前检查 `< 0.5f` 与 `>= 32767.5f`，并再次检查 `cal` 在 `1..0x7FFF`；Roller72 的 2047.9998 会舍入为 2048。
- 校验通过后才写 CONFIG（低 12 位回读）与 CAL（全 16 位回读），成功后才更新 `_cur_lsb`/`_shunt_res`。
- **非阻塞观察**：若 CONFIG 或 CAL 写入成功但回读失败，`_configure()` 返回 false，而硬件寄存器可能已被更新；`_cur_lsb`/`_shunt_res` 仍为旧值，`Power_Class::begin()` 又忽略 `beginCompatible()` 返回值并继续使用 `Ina226`。正常硬件下读回失败概率低，但失败路径不是完全原子回滚。建议在失败时回滚旧 CONFIG/CAL，或至少记录 `beginCompatible()` 失败；非阻塞。

## 构建与运行环境

- 主机：macOS arm64。
- 工具链：`arduino-cli 1.6.0`，Arduino-ESP32 `3.3.13`。
- 依赖：M5Unified PR head `8a7b28cdf734318b15c478313cd61ce49aea64b9` + M5GFX `33fecf6`（已合入 #471，含 `board_M5Roller72`）。
- 最小探针：`code/m5u474.ino`，调用电池/充电/扩展输出 API、`INA226_Class::beginCompatible()`、BMI270 `setINTPinActiveLogic(false)` / `setMotionInterrupt(true/false)`、`lightSleep()` 与 `deepSleep()`。

## 执行过程与证据

1. **条目检查**：`gh pr view 474` 显示 OPEN、authored `ainyan03`、comments=[]、reviews=[]、changedFiles=5、commits=1；base 为 #470 合并提交 `c158d10`；GitHub CI 各 job 均为 SUCCESS。
2. **实时设备列表**：`GET /api/v1/devices` 返回 45 个 profile（44 个 creatable），无 `roller72`/`m5roller72`（`evidence/device-profiles.txt`）。
3. **构建**：
   - `esp32:esp32:esp32s3`：545123 B / 41%，Global 26468 B / 8%，exit 0。
   - `esp32:esp32:esp32c3`：428060 B / 32%，Global 17296 B / 5%，exit 0。
   - `esp32:esp32:esp32`：507814 B / 38%，Global 27092 B / 8%，exit 0。
   - 三目标均 0 warning/error（`evidence/build.txt`）。
4. **源码一致性**：`check_inl_sources.py --hub src/M5Unified.cpp --root src --macro M5UNIFIED_IMPLEMENTATION` 输出 `39 files included directly, 40 reachable, 40 *.inl under src` 与 `OK`（`evidence/source-check.txt`）。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | PASS | ESP32-S3/C3/ESP32 Arduino 构建通过，0 warning/error |
| review | PASS | 6 项改动逐项源码核对，无阻塞问题；1 条非阻塞失败路径观察 |
| transport / device_response / visual_or_physical | NOT RUN | 无 Roller72 实机或虚拟设备 profile |

## 未使用虚拟机验证的原因

本机 Device Service 实时设备列表包含 45 个 profile（44 个可创建，`atom-echo` 至 `unit-c6l`），没有任何 `roller72` 或 `m5roller72` profile；因此无法导入最小 sketch、创建会话并采集串口与画面。该 PR 的改动集中在 Roller72 的睡眠引脚保持、充电状态、INA226 0x41、BMI270 motion interrupt 与 `lightSleep()` EXT0 清理，现有虚拟设备模型不能替代这些硬件路径。

## 未覆盖项与风险

- `hardware validation`：NOT RUN。睡眠电流、充电保持/断电策略、充电中拔 USB 的漏电、BtnB 唤醒、0x41 INA226 唤醒状态、BMI270 motion wake、`lightSleep()` → `deepSleep(us, false)` 真实时序均未实测。
- `virtual-device validation`：NOT RUN，原因见上。
- INA226 回读失败后的寄存器/软件系数一致性仅做代码级分析，未注入 I2C 故障验证。
- 0x41 恢复写入失败未记录日志，实际电机侧 INA226 恢复行为未运行验证。

## 交付

- 只读评审：未修改上游 PR 分支，未关闭 PR，未 push 代码。
- GitHub 评论（英文，唯一一条）：https://github.com/m5stack/M5Unified/pull/474#issuecomment-7930277292
- PR 保持 `OPEN`。
