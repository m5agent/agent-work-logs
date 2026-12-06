# ESPHome feat-axp StickC Plus AXP192 样例与首轮虚拟验证报告

## 背景

- 来源：`m5stack/esphome-yaml#130` 的新评论（comment id `7404403798`）。维护者表示该仓库的
  AXP 组件已弃用，AXP192/AXP2101 在 `m5stack/esphome` 的 `feat-axp` 分支重构，并新增了
  helper component；要求 m5agent 用新仓库为 StickC Plus 建一个样例并做首轮测试。
- 目标：在不修改上游仓库、不 push 的前提下，产出可用的 StickC Plus YAML，验证新 AXP192
  配置接口能通过校验、能编译、能在 `stickc-plus` 虚拟设备上启动并显示。
- 约束：只回复一条评论；不关闭 PR、不 push、不改他人仓库；结论必须有可复现证据。

## 结论

- 状态：`PARTIAL`。构建、镜像组成、虚拟设备启动和显示均通过；真机和部分外设行为未验证。
- 关键判断：新分支的 AXP192 不再使用 `channel:`，改为 `rail:`；显示/外设电源可以用新增的
  `regulator:` provider 表达，`regulator` 的 setup 优先级高于 display，因此 `always_on`/
  `boot_on` 的 LDO3 会在 ST7789 初始化前打开。
- 改动范围：只新增本地样例与测试记录，没有修改 `m5stack/esphome` 或 `m5stack/esphome-yaml`。

## 新分支接口差异

旧 `esphome-yaml` 组件：

```yaml
output:
  - platform: axp192
    type: range
    channel: DLDO2
```

新 `feat-axp` 组件：

```yaml
output:
  - platform: axp192
    rail: LDO2

regulator:
  - platform: axp192
    rails:
      - rail: LDO3
        voltage: 3000
        always_on: true
```

源码依据（`m5stack/esphome @ 3572bd6`）：

- `esphome/components/axp192/__init__.py:65-73`：新 rail 名称为
  `DCDC1/DCDC2/DCDC3/LDO2/LDO3/LDOIO0/EXTEN`。
- `esphome/components/axp192/output/__init__.py:63-70`：输出平台使用 `rail_schema(...)`，
  不再接受 `channel`。
- `esphome/components/regulator/regulator.cpp:59-82`：`Regulator::setup()` 先设置启动电压，
  再按 `boot_on`/`always_on` 打开输出。
- `esphome/components/regulator/regulator.cpp:107-111`：regulator priority 为 `HARDWARE`。
- `esphome/components/st7789v/st7789v.cpp:148`：ST7789V display priority 为 `PROCESSOR`。
- `esphome/components/axp_base/axp_base.h:247`：AXP hub priority 为 `IO`。

顺序为 hub (IO=900) → regulator (HARDWARE=800) → display (PROCESSOR=400)，所以 LDO3 在
display 初始化前上电。新 hub 的 `setup()` 只探测总线并初始化模型，不再像旧实现那样在
setup 里关闭 DLDO3（`esphome/components/axp_base/axp_base.cpp:19-60`）。

## 样例

文件：`code/stickc-plus.yaml`。要点：

- `board: m5stick-c`，ESP-IDF framework。
- I2C SDA/SCL = GPIO21/22；SPI CLK/MOSI = GPIO13/15。
- AXP192 地址 0x34，hub id `pmu`。
- LDO2 作为背光亮度输出（2500–3300 mV），light `LCD Backlight` 使用 `restore_mode: ALWAYS_ON`。
- LDO3 作为 panel logic regulator，3000 mV，`always_on: true`，`startup_delay: 10ms`。
- ST7789V 135×240，TTGO TDisplay preset 的 `backlight_pin` 显式设为 `no`，offset 52/40，
  rotation 270。
- 按键 GPIO37/39，IR GPIO9，红色 LED GPIO10（LEDC，inverted），不包含 Core2 专用的
  AXP LED/vibration 开关。

`external_components` 使用：

```yaml
external_components:
  - source: github://m5stack/esphome@feat-axp
    components: [axp192, axp_base, regulator]
```

## 执行

- 环境：macOS；ESPHome 2026.11.2；Python 3.13 venv；ESP-IDF 5.5.6；Device Service
  `stickc-plus` esp32sim profile。
- 配置校验：

```text
$ esphome config stickc-plus.yaml
INFO Configuration is valid!
```

- 编译：

```text
$ esphome compile stickc-plus.yaml
Total image size: 941423 bytes
m5stickc-plus.bin binary size 0xe5de0 bytes.
Flash: [=====     ] 51.3% (used 941423 bytes from 1835008 bytes)
INFO Created: .../build/firmware.factory.bin
INFO Successfully compiled program.
```

- 合并镜像：`firmware.factory.bin` 1,007,072 bytes，SHA256
  `3450c5c2bef45d0a4918edb658f7f7467d2bcb013d81a5665c1c7def74cbc85d`。上传到本地
  Device Service 后归一化为 4 MiB flash 镜像，SHA256
  `66ddff1e859ab3142230b2e7819293a1eb58200997af445dc3dca6abc07ef74b`。
- 虚拟设备 session `821b62f9d1974e02a6b56777e3710291`，`esp32sim`，state `running`。
- 串口关键行：

```text
[D][axp_base:020]: Setting up AXP192...
[C][component:164]: Setup display took 394ms
[C][axp_base:125]:   DCDC1: on, 700 mV
[C][axp_base:125]:   LDO2: on, 3300 mV
[C][axp_base:125]:   LDO3: on, 3000 mV
[C][regulator:100]:   Boot on: YES
[C][regulator:101]:   Always on: YES
[I][app:130]: setup() finished successfully!
```

- 帧：`evidence/frame.png`，135×240 RGB，SHA256
  `d09af908a418a73977e9c8722bf163aeae223851b9a6fbd38093451be0a222e8`，内容为 ESPHome
  R/G/B 测试卡，不是黑帧。

## 对照实验

去掉 `always_on`/`boot_on`（保留 `voltage: 3000`）再编译并在同一 profile 启动，session
`a4dfcdfa825d4dda99c2c92d7867a5c9`：串口仍显示 `LDO3: on, 3000 mV`，帧 SHA256 与主样例
完全相同。说明 esp32sim 的 AXP192 模型默认保持 LDO3 开启，虚拟对照无法复现冷启动时
LDO3 未上电的黑屏；`always_on` 的时序必要性只能由源码优先级和真机验证支撑。

## 发现

1. 新组件可用：`axp192` hub、`output.rail`、`regulator.rails` 在 ESPHome 2026.11.2 上
   config/compile/boot 均正常。
2. 新分支的 `esphome/components/axp192/README.md` 仍是旧接口：第 58 行仍引用
   `github://m5stack/esphome-yaml/components`，第 179–191 行仍使用 `channel: DCDC3/DLDO3/DLDO2`。
   迁移文档需要同步，否则用户会照着 README 写出新组件不接受的配置。
3. `regulator` 目前在 `feat-axp` 里是 provider-only，样例直接使用 provider 接口即可；
   没有依赖尚不存在的 consumer 层。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | PASS | `esphome config` + `esphome compile` 成功，factory 镜像生成 |
| flash | PASS（虚拟） | 合并镜像被 Device Service 接收并启动，bootloader/分区表正常 |
| transport | PASS（I2C） | 串口 I2C scan 找到 0x34，AXP192 寄存器 dump 正常 |
| device_response | PASS（虚拟） | AXP192 轨状态与 regulator 配置一致 |
| data_behavior | NOT RUN | 未对 ADC/按键/IR/LED 做输入-响应验证 |
| visual_or_physical | PARTIAL（虚拟） | 测试卡帧正常；真机冷启动/背光/按键/IR/LED 未验证 |

## 验证边界

- 没有物理 M5StickC Plus；冷启动 LDO3 默认状态、实际背光亮度、按键 GPIO37/39、IR GPIO9、
  红色 LED GPIO10 均未做硬件验证。
- esp32sim 不建模 AXP192 冷启动轨默认值，因此无法用虚拟设备复现“LDO3 未上电导致 ST7789
  初始化丢失”的失败路径；对照实验证实了这一点。
- 没有提交上游 PR，也没有 push 到任何仓库；样例只在本地记录中。

## 风险与回滚

- 无不可逆操作；未修改上游仓库、未关闭 PR、未 push。
- 若后续真机验证发现 LDO3 时序仍不够早，可在 `on_boot` 中用更高优先级显式打开 LDO3，
  或把 regulator 的 `startup_delay` 调小；当前样例已经按 `HARDWARE` 优先级先于 display。
