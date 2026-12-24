# M5GFX PR #478 评审报告

## 1. 目标与条目信息

- 仓库：`m5stack/M5GFX`
- PR：[#478](https://github.com/m5stack/M5GFX/pull/478)
  「esp32: avoid fallback to removed driver/i2s.h when esp_driver_i2s is absent」
- 作者：`ainyan03`；状态：OPEN，MERGEABLE，draft=false；书写语言：英文
- base：`c2bf449bcbe5f378c75c0a4a3205f58f9d84a465`（develop）
- head：`2cd41e3eb1519811207877f7461ad2daadd07c46`（1 提交，4 文件，+53/-3）
- 处理前 comments / reviews：0 / 0（m5agent 未回复过）

## 2. 改动范围

1. `src/lgfx/v1/platforms/esp32/Bus_Parallel8.hpp`
   - 将 `<driver/i2s.h>` 兜底 include 改为 `#elif __has_include(<driver/i2s.h>)`。
   - 三者都不存在时，用 `LGFX_I2S_PORT_T_COMPAT` 保护提供 `typedef int i2s_port_t;`，
     并在未定义时提供 `I2S_NUM_0` / `I2S_NUM_1`。
2. `src/lgfx/v1/platforms/esp32s2/Bus_Parallel8.hpp`、`Bus_Parallel16.hpp`
   - 同上，但 ESP32-S2 只提供 `I2S_NUM_0`（S2 仅一个 I2S 端口）。
3. `src/lgfx/v1/platforms/esp32/Panel_CVBS.inl`
   - 显式 `__has_include` 引入 `<esp_idf_version.h>` 与 `<esp_intr_alloc.h>`。
   - 当 `<driver/i2s_std.h>` 不存在但 `ESP_IDF_VERSION >= 5.0.0` 时也定义
     `LGFX_I2S_STD_ENABLED`，使 Panel_CVBS 走 LL DAC 与单参数
     `rtc_clk_apll_enable(true)` 路径，不再回退到 IDF 6 已移除的
     `<driver/i2s.h>` / `<driver/dac.h>`。
   - 把 `<hal/dac_ll.h>` 等头文件的 include 移到 `LGFX_I2S_STD_ENABLED` 条件块下。

## 3. 源码事实核验

- ESP-IDF v6.1 中 `components/esp_driver_i2s/include/driver/` 只有
  `i2s_common.h`、`i2s_etm.h`、`i2s_pdm.h`、`i2s_std.h`、`i2s_tdm.h`、
  `i2s_types.h` 与 `lp_i2s*.h`；`driver/i2s.h` 与 `driver/dac.h` 不存在。
- IDF v6.1 的 `i2s_types.h` 定义 `I2S_NUM_0/1/2/AUTO`，但不再定义 `i2s_port_t`。
  M5GFX 的 `platforms/esp32/common.hpp` 在 IDF>=6 已有
  `LGFX_I2S_PORT_T_COMPAT` + `typedef int i2s_port_t;`；PR 在 Bus 头文件中沿用同一
  宏保护，避免与后续 `common.hpp` 重复定义。
- 四个 Bus 头文件均在 `common.hpp` 之前处理 i2s include；`lgfx_v1_platforms.cpp`
  在 ESP32 目标编译 `esp32/Bus_Parallel8.inl` 与 `Panel_CVBS.inl`，在 ESP32-S2 目标
  编译 `esp32s2/Bus_Parallel8.inl` 与 `Bus_Parallel16.inl`。
- `I2S_NUM_1` 只在 ESP32 目标提供；ESP32-S2 的 Bus 代码只引用 `I2S_NUM_0`。
- `Panel_CVBS.inl` 的 `dac_ll_*` 调用在新旧分支中使用相同底层 DAC 硬件，仅从
  废弃的 legacy DAC/I2S API 切到 LL API；`hal/dac_ll.h` 在 IDF 5/6 的 ESP32 上存在。
- `esp_intr_alloc.h` 提供的 `esp_intr_alloc/free/disable` 原本被
  `Panel_CVBS.inl` 使用，显式 include 不引入行为变化。

## 4. 复现与验证

### 4.1 构建环境与“无 esp_driver_i2s”场景

- 环境：macOS arm64，ESP-IDF v6.1（`IDF_VERSION 6.1.0`），xtensa-esp-elf 15.2.0。
- 探针：`code/probe/`，`main.cpp` 调用 `M5GFX::init()` 后绘制测试画面并打印
  `PR478_PROBE_DONE`。
- 场景构造：把 M5GFX 仓库复制到测试目录，在 IDF>=6 的
  `COMPONENT_REQUIRES` 中删掉 `esp_driver_i2s`（仅此一个 token；diff 见
  `evidence/probe-cmakelists-diff.txt`），使编译 include path 不含
  `esp_driver_i2s/include`。`esp_hal_i2s` 的 HAL include path 仍存在，但它不提供
  `driver/i2s*.h`。
- 验证 include path 的真实状态：

```text
[esp32]   i2s-related include tokens: -I.../esp_hal_i2s/include -I.../esp_hal_i2s/esp32/include
[esp32s2] i2s-related include tokens: []
header-presence-check rc=0（driver/i2s_types.h、driver/i2s_std.h、driver/i2s.h 均不存在；
esp_idf_version.h、hal/dac_ll.h、esp_intr_alloc.h 存在）
```

### 4.2 base 失败

- ESP32：`fatal error: driver/i2s.h: No such file or directory`，位置
  `platforms/esp32/Bus_Parallel8.hpp:37`。
- ESP32-S2：同上，位置 `platforms/esp32s2/Bus_Parallel8.hpp:35` 与
  `platforms/esp32s2/Bus_Parallel16.hpp:35`。
- 完整日志：`evidence/build-base-idf6-ni2s.log`、
  `evidence/build-base-s2-idf6-ni2s.log`。

### 4.3 head 通过

- ESP32 与 ESP32-S2 目标在同样无 i2s include path 的条件下构建 exit 0
  （`build-head-idf6-ni2s.log`、`build-head-s2-idf6-ni2s.log`），M5GFX/Platform
  日志中无 warning/error。
- 预处理 `lgfx_v1_platforms.cpp`（esp32，head flags）确认定义
  `LGFX_I2S_PORT_T_COMPAT 1` 与 `LGFX_I2S_STD_ENABLED`，`dac_ll_power_on` 出现
  2 次、`dac_i2s_enable` 出现 0 次；即 Panel_CVBS 走了 LL DAC 新分支。

### 4.4 虚拟设备验证（virtual-device validation）

- 设备 profile：Device Service `core2`（`runtime=esp32sim`，ESP32，ILI9342C/E
  320x240，16 MiB flash）。
- 构建产物：`merged` 镜像 SHA256
  `8014949760e2b6645efb9be46f8ff4a1496fa2c4710eacbec9cab82eb8e56f15`，
  375952 bytes；firmware id/sha256
  `bbe0cfae07816a192ca67f3f91b015ffce36a1c4d601b6ffe88f1f79bb82206c`。
- 会话：`f54d7e9a30e947ac9a5c8a61aefce737`，结束时状态 `stopped`。
- 串口关键行：
  - `I (123) board_detect_m5: ILI9342 read-back ... -> ILI9342C`
  - `I (123) M5GFX: [Autodetect] M5StackCore2`
  - `PR478_PROBE_INIT ok=1 board=2 width=320 height=240`
  - `PR478_PROBE_DONE ok=1 board=2 width=320 height=240`
- 画面：320x240 PNG，1166 bytes，SHA256
  `24d0ba38d3b6253d67f8046e3f1874e15e7c56f4f6168a36f888fda88a2aab90`；
  内容为左半红、右半蓝的测试图与文字 `PR478 IDF6 no-i2s` / `board=2 320x240`。
- 结论：在没有 `esp_driver_i2s` 头文件的 ESP-IDF 6.1 构建下，M5GFX 能完成 8-bit
  并口显示屏（Core2）的板型识别、初始化与绘制。

### 4.5 CI

- head 的 38 项检查全部 `SUCCESS`：Arduino 2.0.17 / 3.1.3 / 3.3.0 / 3.3.13 / 4.0.0、
  IDF 5.1.6 / 5.4.3 / 5.5.2 / 6.0.2 矩阵，以及 SourceCheck 与 translation unit
  consistency（`evidence/ci-checks.json`）。CI 为构建验证，不含运行时行为。

## 5. 结论与备注

- 结论：未发现阻塞问题，建议合并。
- 非阻塞观察：当前 `CMakeLists.txt` 在 `IDF_VERSION_MAJOR >= 6` 时已把
  `esp_driver_i2s` 写入 `COMPONENT_REQUIRES`，所以默认 ESP-IDF 组件构建仍可找到
  `<driver/i2s_types.h>` / `<driver/i2s_std.h>`。本 PR 的兜底针对**不暴露该组件头文件**
  的构建路径（如去除该依赖或非 CMake 编译环境）；本次通过测试副本移除该依赖完成了
  精确复现与验证。

## 6. 未覆盖项与风险

- 实机运行与 Panel_CVBS CVBS 输出：`NOT RUN`（无 ESP32 实机，虚拟 Core2 无 CVBS 观测链路）。
- 本机 Arduino-ESP32 构建：`NOT RUN`，仅引用 PR CI 结果。
- ESP-IDF 6.1.1 精确版本：`NOT RUN`（本机 v6.1）；6.1.1 的 `dac_ll_pad_*` 分支是
  base 已有代码，本次未改动其逻辑。
- ESP-IDF 5.x 在缺 `esp_driver_i2s` 时的分支与运行时：`NOT RUN`；PR CI 的 IDF 5.x
  任务为默认组件构建。
- 回滚：本记录仅做只读评审；未修改上游仓库、未提交 PR 代码、未关闭条目。
