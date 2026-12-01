# m5stack/esphome#6 Unit Roller485 组件评审报告

## 1. 目标与背景

PR #6 新增 `m5_unit_roller485` ESPHome 组件，用于 M5Stack Unit Roller485（U182，
STM32G431 + DRV8311 + 磁编码器，I2C 0x64 / RS485）。组件结构：

- hub：`M5UnitRoller485`（`i2c::I2CDevice` + `PollingComponent`，默认 1 s）
- `sensor`：speed、position、current、voltage、temperature、encoder
- `text_sensor`：status
- `switch`：motor、stall_protection
- `select`：mode（Speed/Position/Current/Encoder）
- `number`：speed、speed_max_current、position、position_max_current、current
- `button`：reset_stall
- `light`：RGB LED

PR 正文声明已在 CoreS3 上实测 speed / position / current 三种模式，并附 Home Assistant
截图；正文没有 YAML 或串口日志。

本轮为只读评审：不关闭 PR、不 push 作者分支、不修改作者仓库，只发一条英文回复。
PR 当时 OPEN、无既有评论、`mergeable=true`。

- PR head：`511df0f25407469538b5ab9128e9dd776f09faee`
- Base：`m5-dev @ 8a412b0a2fa01b0d861c3f40a1f5b1ab78f4ac8e`
- 变更：25 个文件，+1270 / -0

## 2. 代码与协议核对

### 2.1 寄存器与传输

组件头文件 `m5_unit_roller485.h` 的寄存器表与公开的单元固件和 Arduino 库逐项一致：

| 寄存器 | 组件用途 | 固件/库 |
| --- | --- | --- |
| 0x00 | motor output | `I2C_OUTPUT_REG`，`motor_output` |
| 0x01 | mode 1..4 | `I2C_MODE_REG`，`MODE_SPEED..MODE_DIAL` |
| 0x0B | write 1 = clear stall | `I2C_RESET_STALLED_PROTECT_REG` |
| 0x0C/0x0D | system status/error | `sys_status` / `error_code` |
| 0x0F | stall protection | `I2C_STALL_PROTECTION_REG` |
| 0x12 | RGB brightness 0..100 | `I2C_RGB_BRIGHTNESS_REG` |
| 0x20/0x50 | position/speed max current | `max_pos_current` / `max_speed_current` |
| 0x30..0x33 | B, G, R, mode | `I2C_RGB_REG`，mode 在 +3 |
| 0x34/0x38/0x3C | VIN / MCU temp / encoder | `I2C_VIN_REG` 等 |
| 0x40/0x60 | speed target/readback | `speed_point` / `motor_rpm * 100` |
| 0x80/0x90 | position target/readback | `pos_point` / `get_legacy_position_cdeg()` |
| 0xB0/0xC0 | current target/readback | `current_point` / `ph_crrent_lpf * 100` |
| 0xFE | firmware version | `I2C_FIRMWARE_VERSION_REG` |

多字节字段为 little-endian，组件 `read_i32_()` / `write_i32_()` 与固件的
`memcpy(&value, ...)` 一致。缩放 `SCALE = 100.0` 对应固件的 0.01 rpm / 0.01 deg /
0.01 mA / 0.01 V，温度与 encoder 用 1.0；UIFlow2 的 `roller485.py` 同样把用户值乘 100
后 `struct.pack("<i", ...)`，与本组件一致。

### 2.2 16 字节 burst read

`connect_()`/`read_settings_()` 一次读取 0x00..0x0F 共 16 字节。固件读路径对
`rx_data[0] <= 0x0F` 准备 `0x0F - rx_data[0] + 1 = 16` 字节，`i2c1_set_send_data()`
的缓冲上限是 600 字节，因此该 burst read 在固件契约内。Arduino 库的逐寄存器读取
不构成反例。虚拟设备上的 raw 回读也表明 0x00/0x01/0x0C..0x0F 被正确解释。

### 2.3 状态与 restore mode

- 固件 `sys_status`：0 standby、1 running、2 error；`error_code` bit0 over voltage、
  bit1 stalled、bit2 over value。组件 `read_settings_()` 对 0/1 直接映射，error 时用
  bit0/bit1 细分，其余落为 "Error"；与固件一致。bit2 没有单独文案，是有意的简化。
- `switch` 的 `publish_state()` 接收硬件电平，基类应用 inversion；`connect_()` 用
  `restore != is_inverted()` 写初始电平，语义与 ESPHome 的 `Switch` 约定一致。
- `setup()` 失败只 `status_set_warning()`，不 `mark_failed()`；`update()` 每秒重试
  `connect_()`，成功后 `status_clear_warning()`。host 测试覆盖了缺单元、晚上线、
  掉线重连和失败写入。
- 默认 `update_interval: 1s`；每次 update 读 16 + 最多 6×4 字节，另加 target numbers
  的 5×4 字节（仅重连时）。对 I2C 总线是温和负载。

### 2.4 LED

首次写入 0x30 时组件写 `{B, G, R, 1}`，其中 0x33=1 是 user-defined 模式；之后只写
3 个颜色字节。固件把 0x30/0x31/0x32 解释为 B/G/R，0x33 为 `rgb_show_mode`；Arduino
库的 `setRGB()` 也是 B/G/R 顺序，`setRGBMode(ROLLER_RGB_MODE_USER_DEFINED)` 写 0x33=1。
组件用 4 字节一次写完，等价于先 setRGB 再 setRGBMode。

亮度 0x12 写 100，颜色由 ESPHome light 的 brightness 缩放；这与代码注释一致。

**观察 1（非阻塞）**：`led_mode_set_` 只在 `connect_()` 里清空，之后 `write_led_()`
只写颜色。Unit 的 OLED 菜单可以把 `rgb_show_mode` 改回 0（固件
`u8g2_disp_menu_8_1()`），此时组件不会知道，`light.turn_on` 的颜色不会显示，直到
ESP 重连/重启。建议每次写 4 字节，或在 `read_settings_()` 里读 0x33=0 时清缓存。

**观察 2（非阻塞）**：V4 固件还有 `MODE_POS_SPEED = 5`，I2C 写模式接受
`< MODE_MAX (6)`；组件 select 只有 1..4，`read_settings_()` 对 >4 不发布。若 mode 5
不由用户使用，建议注释说明；若要支持，需要第 5 个选项。

### 2.5 多实例

`MULTI_CONF = True`，默认地址 0x64。组件允许 `address:` 覆盖，但没有暴露固件的 0xFF
改址寄存器。`esphome config` 对两个默认 0x64 的 hub 不报错，运行时会指向同一颗 Unit。
**观察 3（非阻塞）**：建议在文档中说明多台 Unit 必须先改址，或去掉 `MULTI_CONF`。

## 3. 执行环境与命令

环境：macOS arm64；CPython 3.13 venv；ESPHome 2026.11.0-dev；ESP-IDF 5.5.6；
本机 Device Service 的 `cores3` QEMU profile（16 MB flash）与 `roller485` Unit 模型
（PORT.A，SDA=2/SCL=1，0x64）。

```bash
# host 单测
script/cpp_unit_test.py m5_unit_roller485

# 组件构建
script/test_build_components.py -c m5_unit_roller485 -t esp32-idf

# probe 配置校验与编译
python -m esphome config code/probe2.yaml
python -m esphome compile code/probe2.yaml

# 合并镜像
python -m esptool --chip esp32s3 merge_bin -o probe2-merged.bin @flash_args
```

虚拟设备请求（脱敏，内部端点不公开）：`device_id=cores3`、`runtime=qemu`、
`units=[{id: roller1, unit_id: roller485, port_id: port-a}]`、TTL 600 s。
会话 `8b150fd6ae3f49b09223dc8cf46c3a11`，固件
`0ed4e9375e2b874f3391c58a52cf12dc98b7355b6a0bd445e2ce15390b138d6a`
（源镜像 `42f68ad9...`，16 MB padded）。

## 4. 结果

### 4.1 Host 单测

`22 tests from 6 test suites` 全部通过，覆盖：

- 缺单元时 warning、不 failed；单元晚到后 `update()` 重连；掉线后再重连
- restore mode（ALWAYS_OFF / DISABLED）与重连时不重写
- 失败写入不发布新状态、warning 置位
- speed/position/current target 的 0.01 缩放与 little-endian
- mode 写入、stall reset 写 1
- LED 的 B/G/R 顺序、0x33=1、亮度 100、离线缓存后补写、后续只写颜色
- 无 light 时不碰 0x33
- 四个 status 文案与 system/error 组合

### 4.2 组件构建与配置

- `test_build_components.py`：`1 passed, 0 failed`
- `esphome config`：`Configuration is valid!`；`probe2.yaml` 中 5 个 number、6 个
  sensor、2 个 switch、1 个 select、1 个 text_sensor、1 个 button、1 个 light 全部生成
- `script/ci-custom.py -c`：exit 0

### 4.3 虚拟设备（CoreS3 + Roller485）

启动：

```
Found device at address 0x64
M5Stack Unit Roller485:
  Firmware version: 3
  Address: 0x64
  Update Interval: 1.000s
setup() finished successfully!
```

整轮串口没有 `Communication failed`，没有重连告警。probe 按 phase 写命令，再用同一条
guest I2C 总线回读 raw 寄存器：

| Phase | raw 回读 | 结论 |
| --- | --- | --- |
| P1 speed | `00=01 01`、`40=F0 49 02 00`、`50=80 38 01 00`、`10=00 00 64` | 电机开、mode=1、target=1500.00 rpm、limit=800.00 mA、亮度 100 |
| P2 position | `00=01 02`、`80=41 23 00 00`、`20=60 EA 00 00` | mode=2、target=90.25 deg、limit=600.00 mA |
| P3 LED | `0F=01`、`30=00 7F FF 01` | stall protection=1；B/G/R=0/127/255、user mode（transition 中） |
| P4 off | `00=00 02`、`0F=00`、`30=00 80 FF 01` | 电机关、stall protection 关；LED 最终 G=128 |
| P5 reset | `00=00 02` | 写 0x0B=1 后 mode/输出不变 |

状态文本：boot `Status Standby (system status 0, error code 0)`；第一次会话在电机开且
写 stall reset 后出现 `Status Running (system status 1, error code 0)`。传感器读数在
模型默认值：`speed=0.00 pos=0.00 cur=0.00 vin=12.00 temp=30.0 enc=0`，与模型 fixture
一致。

### 4.4 模型边界

Device Service 的 Roller485 模型是 `implemented`、`model_completeness=partial`，只
覆盖 I2C 寄存器/事务面：不模拟 FOC/电机/负载/温升；actual speed/position/current 是
只读 fixture；没有 RGB 的 QOM 属性；`fault`/`system-state` 不能注入。因此：

- 非零 readback 的缩放只有 host 单测覆盖；
- LED 证据是 guest raw 回读 + host 单测；
- stall-reset 的清故障效果无法在模型上观测（host 测试覆盖写入字节）；
- 实机电机/负载/堵转/光学/RS485 均 NOT RUN。

## 5. 评审意见

未发现阻塞性缺陷。建议作者：

1. 决定 0x33 的恢复策略（每次写 4 字节，或读 0x33 后清缓存），避免 Unit OLED 菜单
   切回 sys-default 后 light 失效。
2. 说明 mode 5（POS_SPEED）是否应暴露；若不暴露，加注释/文档。
3. 说明多 Unit 必须先在 Unit 侧改址，或去掉 `MULTI_CONF`。
4. 在 PR 正文补充 CoreS3 实测的 YAML 和 UART 日志，并注明 Unit 固件版本（V3/V4）。

## 6. CI 说明

`script/build_codeowners.py --check` 在当前 `m5-dev` 基线上失败，但原因是大量既有组件
缺条目（`aw87559`、`aw88298`、`axp192`、`axp2101`、`dual_kmeter`、`ftservo/*`、
`lp5562`、`m5_chain_*`、`m5_module_4relay`、`m5_powerhub` 等），与本 PR 无关。重新生成
后 `m5_unit_roller485` 条目本身与生成结果一致。详见 `evidence/11-ci-notes.md`。

## 7. 未覆盖项与风险

- 实机：电机转动/带载、真实堵转跳闸与恢复、电流/温度、LED 光学、OLED 菜单、RS485
  帧层与电气均 `NOT RUN`。
- 虚拟设备只验证 I2C 寄存器/事务面，不能描述 FOC 行为或电气特性。
- `fault`/`system-state` 不可注入，status 只验证了 Standby/Running；其余文案由 host
  单测覆盖。
- 模型固件版本为 3，公开源码为 V4；组件使用的寄存器子集在两者中一致。
- 若 Unit 固件版本变化导致 0x0B/0x0F/0x33 语义变化，需要重新核对。
