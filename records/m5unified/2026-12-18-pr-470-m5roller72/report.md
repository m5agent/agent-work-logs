# M5Unified #470 复核报告：M5Roller72 板级支持

## 背景

- 来源：https://github.com/m5stack/M5Unified/pull/470 ，标题 *Add M5Roller72 board support*，作者 `zhenquan-yao`（外部贡献者），英文条目。
- 条目状态：OPEN；复核前 comments 为空、reviews 为空；`mergeable` 未合并且未关闭。
- Base：`f1a571ffcd63816153c429d3d3711f63ff7e9334`（develop）。
- PR head：`6575b0912136658b37dab9b82579796a21a4bbe7`（单提交 `Add M5Roller72 support`）。
- 配套 PR：https://github.com/m5stack/M5GFX/pull/471 （head `330dfd810bc5ba4a5b746b14d013a9e1753352e4`，同作者；2026-12-18 复核期间重新打开）。
- 改动文件（10 个，+470/-6）：`README.md`、`examples/Basic/HowToUse/HowToUse.ino`、`src/M5Unified.hpp`、`src/M5Unified.inl`、`src/utility/Power_Class.hpp`、`src/utility/Power_Class.inl`、`src/utility/imu/BMI270_Class.hpp`、`src/utility/imu/BMI270_Class.inl`、`src/utility/power/INA226_Class.hpp`、`src/utility/power/INA226_Class.inl`。

## PR 改动

1. **板卡引脚与按钮**：`_pin_table_i2c_ex_in` 新增 Roller72 行（内部 I2C SCL=G2/SDA=G1，Port A SCL=G14/SDA=G15）；`_begin` 将 G0/G3/G5/G6 设为输入；按钮位用 G0/G5/G6 低有效。
2. **Power.begin**：Roller72 分支配置 G16 输入、G21 输出低、G47 输出高、G17 输出高；用 `beginCompatible()` 以 10 mΩ 分流、8.192 A 满量程、250 µA/LSB 配置 INA226；`_wakeupPin = G5`。
3. **电源/充电/扩展输出**：`getChargeStateCaps` 返回 `charging | not_charging`；`getChargeState` 先读 G17 锁存，禁用返回 not_charging，否则读 G16 低有效（NCHRG）；`setBatteryCharge` 控制 G17（开时同时拉高 G47）；`setExtOutput` 控制 G47/G21；`getExtOutput` 读 G21 锁存；`getBatteryVoltage` 用 INA226 bus - shunt，`getBatteryLevel` 除以 2；`getBatteryCurrent` 取反（shunt 放电为正）。
4. **深睡/关机**：新增 `_roller72DeepSleep(timer_us, timer_keep, keys_wake)`；先将 0x40/0x41 两个 INA226 置 power-down，再将 0x68 BMI270 置 advanced power save，失败时回滚；按键唤醒用 G5 ext0 active-low；随后将 G33/G48/G11/G7/G45/G21/G47 驱动到关闭状态，释放 LCD/Grove 及 I2C 管脚，调用 `gpio_deep_sleep_hold_en()` 后 `esp_deep_sleep_start()`。`powerOff()`/`timerSleep()`/`deepSleep()` 均接入该路径；`Power.begin` 在唤醒后调 `gpio_deep_sleep_hold_dis()`。
5. **BMI270**：`setMotionInterrupt(true)` 清除 `INT_MAP_DATA(0x58)` 低 4 位 data-ready 映射，按 `_int_pin_active_high` 写 `INT1_IO_CTRL(0x53)`（0x08 或 0x0A），置 `INT1_MAP_FEAT(0x56)` bit6；新增 `setINTPinActiveLogic(bool)` 覆盖基类虚函数；`setMotionInterrupt(false)` 只清 feature 使能位。README 增加 Roller72 motion wake 示例。
6. **INA226**：新增 `beginCompatible(cfg)`（只读 CONFIG 寄存器确认器件存在，不校验 die ID），写 CONFIG 后用低 12 位回读校验，CALIBRATION 回读全 16 位校验；`config()` 保持原截断行为，`beginCompatible()` 对 calibration 四舍五入。
7. **文档**：README 新增 Roller72 motion wake 章节；未在 ESP32-S3 Supported devices 列表加入 M5Roller72。

## 代码审查结论

### 1. 深睡管脚保持无效（需在合并前处理/确认）

- 代码位置：`src/utility/Power_Class.inl:2562-2563` 仅调用 `gpio_deep_sleep_hold_en()`；全文 grep 无 `gpio_hold_en()`；`src/utility/Power_Class.inl:1189` 在唤醒后的 `Power.begin()` 调用 `gpio_deep_sleep_hold_dis()`。
- 依据：ESP-IDF v5.5 GPIO 文档（https://docs.espressif.com/projects/esp-idf/en/v5.5.2/esp32s3/api-reference/peripherals/gpio.html ）对 `gpio_deep_sleep_hold_en()` 的 Note 1 说明：对数字 IO，该 API 只有在对应管脚已通过 `gpio_hold_en()` 使能 pad hold 后才生效；Note 2 说明 active 模式下未被 `gpio_hold_en()` 锁定的管脚可自由改变。ESP-IDF 测试 `components/esp_driver_gpio/test_apps/gpio/main/test_gpio.c` 的深睡保持用例对非 P4 目标同时调用 `gpio_hold_en(pin)` 与 `gpio_deep_sleep_hold_en()`。
- 影响：PR 注释声称 `gpio_deep_sleep_hold_en()` 会在深睡期间保持 G33 电机供电、G48 光耦、G11 RS485、G7 背光、G45 LCD、G21 Grove、G47 VSYS、G17 充电使能等状态并在唤醒后释放；未调用 `gpio_hold_en()` 时这些数字管脚不会按预期锁存，深睡期间回到默认高阻/复位态。G7 是 active-low 背光 PMOS 栅极，G17 是充电使能，浮空电平可能使背光意外点亮或充电状态不符合 `setBatteryCharge()` 约定；`setBatteryCharge(true)` 后深睡保持充电的说法也需要确认。
- 修复方向：对必须保持的管脚逐个 `gpio_hold_en()`（释放顺序与 M5.begin 中 Display.init 先于 Power.begin 的执行顺序需要配套处理），或明确声明依赖板级外围上下拉并更新注释/测试。

### 2. 合并依赖 M5GFX #471

- `board_t::board_M5Roller72` 由配套 M5GFX PR #471 在 `src/lgfx/boards.hpp` 新增（id 37），当前 M5GFX develop 没有该枚举。
- 本 PR CI 中 `esp32:esp32:esp32s3 (3.2.1)`、`esp32s3 (IDF 5.2.6)`、`esp32s3 (IDF 6.1)` 均因 `'board_M5Roller72' is not a member of 'm5::board_t'` 失败（见 evidence）。
- 使用 M5GFX PR #471 head 时，本机 ESP32-S3/ESP32-C3/ESP32 构建通过。需要先合入 M5GFX #471 或同步合并；本 PR 单独合并会破坏 develop 的 S3 构建。

### 3. 其余代码路径

- `setINTPinActiveLogic` 正确覆盖 `IMU_Base` 虚函数；`setMotionInterrupt` 对 `INT_MAP_DATA(0x58)` 用 `& 0xF0` 清掉 INT1 映射、保留 INT2 位，`INT1_IO_CTRL(0x53)` 的 bit1 电平与 bit3 使能组合正确。
- `INA226_Class::beginCompatible` 的 CONFIG 低 12 位和 CALIBRATION 全 16 位回读、250 µA/LSB 四舍五入到 2048 与 INA226 计算一致；`config()` 旧行为未变。
- 按钮 raw bits、内部/外部 I2C 表与 M5GFX #471 的 board spec 一致；`Power_Class.inl` 中 Roller72 分支均位于 `CONFIG_IDF_TARGET_ESP32S3` 条件内，本机 ESP32-C3 与 ESP32 构建通过，无跨目标编译回归。
- README 的 ESP32-S3 支持列表缺少 M5Roller72，属文档小项。

## 构建与运行环境

- 主机：macOS arm64。
- 工具链：`arduino-cli 1.6.0`，Arduino-ESP32 `3.3.13`（已安装 core `esp32:esp32 3.3.13`）。
- 依赖：M5Unified PR #470 head `6575b0912136658b37dab9b82579796a21a4bbe7`；M5GFX PR #471 head `330dfd810bc5ba4a5b746b14d013a9e1753352e4`。
- 最小探针：`code/m5u470.ino`，调用 `M5.begin()`、电量/电流/充电/扩展输出 API，并在 Roller72 上调用 BMI270 `setINTPinActiveLogic(false)`、`setMotionInterrupt(true/false)`，随后 `deepSleep(1000000, true)`。

## 执行过程与证据

1. **条目检查**：`gh pr view 470 --repo m5stack/M5Unified --json ...` 显示 `OPEN`、comments=[]、reviews=[]、changedFiles=10、commits=1、作者 `zhenquan-yao`；`gh api repos/m5stack/M5Unified/issues/470/comments` 返回 `[]`。配套 M5GFX #471 为 OPEN，head `330dfd8`。
2. **实时设备列表**：`GET http://127.0.0.1:8787/api/v1/devices` 返回 45 个 device_id（atom-echo … unit-c6l），无 `roller72`/`m5roller72`；在 esp-emulator 源码中检索 `roller72` 无结果。因此无可用虚拟设备 profile，也未借用其他板卡替代。
3. **构建**：
   - `arduino-cli compile --fqbn esp32:esp32:esp32s3`：Sketch 539171 bytes / 41%，Global 26452 bytes / 8%，exit 0。
   - `--fqbn esp32:esp32:esp32c3`：426780 bytes / 32%，exit 0。
   - `--fqbn esp32:esp32:esp32`：503090 bytes / 38%，exit 0。
   - 完整输出见 `evidence/build.txt`。
4. **源码一致性与补丁**：`check_inl_sources.py --hub src/M5Unified.cpp --root src --macro M5UNIFIED_IMPLEMENTATION` 输出 `M5Unified.cpp: 39 files included directly, 40 reachable, 40 *.inl under src` + `OK`；`patches/0001-pr470.diff` 为 `git diff f1a571f..HEAD`，对 base 解包目录 `git apply --check` 通过。
5. **CI 失败取证**：通过 GitHub Actions jobs API 拉取失败日志，错误行均为 `'board_M5Roller72' is not a member of 'm5::board_t'`（`M5Unified.hpp:437` 首次报错，随后 `Power_Class.inl`、`M5Unified.inl` 多处同因）；非 S3 job 通过/待运行，无其他错误。日志见 `evidence/ci-*-s3-fail.log`。
6. **文档交叉引用**：已核对 M5Unified 引脚表与 M5GFX #471 的 `extras/board_spec/generated/m5unified_pin_table/esp32s3.json` 一致（内部 I2C SCL=2/SDA=1，Port A pin1=14/pin2=15）。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | PASS（配 M5GFX #471） | ESP32-S3/C3/ESP32 Arduino 构建通过；对 M5GFX develop 的 S3 CI FAIL 已记录 |
| transport | NOT RUN | 无 Roller72 实机/虚拟设备 |
| device_response | NOT RUN | 无 Roller72 实机/虚拟设备；INA226/BMI270/按钮/充电仅代码级检查 |
| visual_or_physical | NOT RUN | 无 Roller72 实机/虚拟设备 |
| review | PARTIAL | 发现深睡 hold 写法问题、M5GFX 合并依赖与 README 列表小项 |

## 验证边界

- 未使用虚拟机验证的原因：本机 Device Service 实时设备列表（45 个 profile）没有 `roller72`/`m5roller72`，esp-emulator 源码也没有 Roller72 模型，因此不能导入最小 sketch 采集串口与画面；没有可用替代板卡模型覆盖这套新板级引脚/电源/深睡逻辑。
- 无 M5Roller72 实机或原理图网络表；深睡实际电流/管脚电平、背光与电机/充电安全状态、BMI270 INT1 唤醒、INA226 电量/电流口径均未测量。
- 未修改或关闭上游 PR，未 push 到作者仓库；仅本地构建与只读评审。

## 风险与回滚

- 本次只读评审，无上游代码改动；若作者按建议修改 `gpio_hold_en()`，需重新在 M5GFX #471 基础上构建并实机复验深睡前后管脚与充电。
- 若维持现状直接合并：S3 CI 会在 M5GFX #471 合并前持续失败；深睡保持意图与实现不一致，需由维护者接受或要求作者修正。
