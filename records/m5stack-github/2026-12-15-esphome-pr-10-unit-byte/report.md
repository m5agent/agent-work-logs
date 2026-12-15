# m5stack/esphome PR #10 Unit ByteSwitch / ByteButton 评审报告

## 背景

- 来源：<https://github.com/m5stack/esphome/pull/10>，作者 New-Kringster，
  PR head `0431f731941edcd23217c2353d25747d148b76c0`，base `m5-dev @ e373ddcfe19e00bdc3915162489988971fc1f1ae`。
- 需求：新增 `m5_unit_byte` 组件，通过 I2C 支持 Unit ByteSwitch（U191, 0x46）与
  Unit ByteButton（U192, 0x47）的 8 路输入和 9 颗 RGB LED；支持二进制传感器、
  RGB 灯以及主机/自动（on_color/off_color）LED 模式，一次 loop 的颜色变化合并为
  单次 REG_COLOR 写。
- 目标：只读评审代码、协议、配置校验和运行时行为；遵从硬件 > 虚拟设备 > host >
  code 证据优先级。不改 PR、不 push、不关闭、只发一条英文回复。

## 结论

- 状态：`PASS`（virtual-device validation + host-level tests + builds；物理硬件
  `NOT RUN`）。未发现阻塞性缺陷。
- 关键判断：
  1. 协议与厂商一致：`M5Unit-ByteButton` 库以 BGR0 小端写 RGB888；两个 Internal-FW
     的寄存器表为 0x00 位图、0x10-0x18 亮度、0x19 模式、0x20-0x43 用户 RGB、0x70/0x90
     自动色、0xFE 固件版本；ByteButton 原理图为上拉+按下接地，位为 0 表示按下，
     ByteSwitch 位为 1 表示开关闭合/ON。LED8 在自动模式由 `lastest_rgb_color[8]`
     驱动，所以 indicator 灯在自动色模式下仍可单独控制。
  2. 组件实现按模型选择地址与极性；`setup()` 写固件版本校验、9 路亮度与 LED 模式；
     `loop()` 合并同轮颜色写入并轮询状态；`validate_unique` 与自动色/通道灯互斥
     校验覆盖重复 channel/led 及冲突配置。
  3. 组件在 `light` 只为非 indicator LED 调用 `set_host_leds()`；仅 indicator 的配置
     不会写 LED 模式/亮度，但固件 boot 默认亮度为 255 且自动模式仍用 REG_COLOR[8]
     驱动 indicator，不构成功能阻塞。组件不调用 0xF0 落盘，Unit 单独复位后会回到其
     保存模式，直到 ESPHome 重启重写；作为边界记录，非阻塞。

## 证据

### 代码或配置

- 组件文件：`esphome/components/m5_unit_byte/{__init__.py,m5_unit_byte.cpp,m5_unit_byte.h}`、
  `binary_sensor/__init__.py`、`light/__init__.py`、`light/m5_unit_byte_light.h`。
- 协议对照：`m5stack/M5Unit-ByteButton@160e454` 的 `src/unit_byte.{hpp,cpp}`；
  `m5stack/M5Unit-ByteSwitch-Internal-FW` 与 `M5Unit-ByteButton-Internal-FW` 的
  `code/app/Core/Src/main.c`（0x46/0x47、状态位图、自动色、LED8 indicator）。
- 原理图：ByteButton 八路按键 10K 上拉、按下接地（active-low）；ByteSwitch 八路
  DPDT 开关在 10K 上拉与地之间切换（位 1 = ON 依作者硬件实测与 PR 约定）。

### 执行

- 环境：ESPHome 2026.11.0-dev（PR checkout），ESP-IDF 5.5.6；本机 Device Service
  API v1，`cores3` esp32sim runtime + Unit Registry `byteswitch` / `bytebutton` 模型。
- 命令与结果：
  - `python -m pytest tests/component_tests/m5_unit_byte/test_init.py -q` → 11 passed。
  - `python script/cpp_unit_test.py m5_unit_byte` → 11 tests from 2 suites passed。
  - `python script/test_build_components.py -e compile -c m5_unit_byte -t esp32-idf`
    → 1 passed, 0 failed。
  - 两个 CoreS3 ESP32-IDF 固件 `esphome compile` 成功；ByteSwitch/ByteButton
    factory.bin SHA256 见 `evidence/static-checks.txt`。
  - 虚拟设备会话（esp32sim，session 创建时设置 state-bitmap，串口采集 STATES 与
    回读 REG_LED_MODE/REG_BRIGHTNESS/REG_COLOR）：
    - ByteSwitch 0xA5/0x00/0xFF → `10100101` / `00000000` / `11111111`；
      mode=1，亮度 255，REG_COLOR 指示灯槽位蓝。
    - ByteButton 0x5A/0xFF/0x00 → `10100101` / `00000000` / `11111111`；
      mode=0，亮度 255，REG_COLOR LED0 红 + 指示灯蓝。
  - 详见 `evidence/virtual-device-summary.txt`、`evidence/*-virtual.json`、
    `evidence/*-state-*-serial.log`。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | PASS | ESP-IDF 5.5.6 组件构建 1/1，两个 CoreS3 固件编译成功 |
| transport | PASS | 虚拟 I2C 读取/写入在 esp32sim + Unit 模型上完成，串口回读寄存器正确 |
| device_response | PASS | 状态位图与 9 路 LED 寄存器回读符合协议（自动色寄存器受模型限制除外） |
| data_behavior | PASS | 位图→binary_sensor 状态、host/自动模式、单次 REG_COLOR 写入在 host 单测和虚拟会话中通过 |
| visual_or_physical | NOT RUN | 无实体 Unit，按键/开关机械、WS2812 光学、级联总线未验证 |
| host tests | PASS | 配置 11/11、C++ 11/11 |
| hardware | NOT RUN | 本机无 Unit ByteSwitch / ByteButton；引用作者正文实测仅作作者证据 |

## 验证边界

- 虚拟模型不保留 0x70/0x90 自动色寄存器写入，因此 `auto0/auto1` 虚拟回读为 0；
  自动色颜色数值只有 host 单测（ByteBus 断言）与源码/协议对照，不等于虚拟设备实测。
- esp32sim 的 Unit 输入只在 session 创建时设置，未覆盖实时状态边沿变化与 IRQ。
- Unit Registry 每个 PORT.A 只能挂一个 Unit，虚拟验证为单 Unit 会话；作者报告的
  Core Basic 双 Unit 级联实测未在虚拟设备上复验。
- 组件不写 0xF0，Unit 单独掉电/复位后模式与自动色回到固件保存值，直至 ESPHome
  重启重新下发；不影响正常上电流程，但属于持久性边界。

## 风险与回滚

- 只读评审，无代码修改、无仓库改动、无 push。
- 若后续实机发现 ByteSwitch 的 ON 方向与位 1 相反，只需交换 `active_low` 约定或
  在 YAML/文档中说明；当前 PR 自带单测与作者硬件测试按位 1=ON。
