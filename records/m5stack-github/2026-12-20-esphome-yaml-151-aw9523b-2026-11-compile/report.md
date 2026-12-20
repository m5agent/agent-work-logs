# m5stack/esphome-yaml #151 AW9523BComponent `input_` 编译失败报告

## 1. 背景

- 来源：<https://github.com/m5stack/esphome-yaml/issues/151>，作者 `jimwsmith`，创建于 `2026-12-20T16:51:39Z`，读取时 OPEN、0 条评论。
- 现象：ESPHome `2026.11.3` 编译时，`esphome/components/aw9523b/aw9523b.cpp:173-174` 报
  `error: 'class esphome::aw9523b::AW9523BComponent' has no member named 'input_'`；作者执行过
  `esphome clean-all compile` 仍相同。
- 目标：定位编译失败根因，实测可行修复路径，并用同语言英文回复一条说明。

## 2. 源码分析

### 2.1 外部组件版本解析

ESPHome 配置中的 `github://m5stack/esphome@feat-aw9523b` 在复现时解析到：

- 分支 HEAD：`b71965a782ff3c52e6873ea10169212400b3d158`
- 时间/标题：2026-12-17 `[aw9523b] Adapt to ESPHome 2026.12.0`
- 该分支 `aw9523b` 历史包含 `e089874e737a3450c63f8a9ea9349a00c8d6022a`（2026-11-18）与更早提交；`b71965a7` 是引入 2026.12 适配的最新提交。

### 2.2 报错代码与基类 API

- `m5stack/esphome@b71965a7` 的 `esphome/components/aw9523b/aw9523b.cpp:164-179`：

  ```cpp
  bool AW9523BComponent::read_inputs_() {
    uint8_t p0;
    uint8_t p1;
    if (!this->read_byte(AW9523B_INPUT_P0, &p0) || !this->read_byte(AW9523B_INPUT_P1, &p1)) { ... }
    this->input_[0] = p0;   // line 173
    this->input_[1] = p1;   // line 174
    this->set_pin_cache_valid_();
    ...
  }
  ```

- `aw9523b.h` 中 `class AW9523BComponent final : public gpio_expander::CachedGpioExpanderComponent<uint8_t, 16>, public i2c::I2CDevice`，自身不声明 `input_`。
- 在 ESPHome `2026.12.1` 的 `esphome/components/gpio_expander/cached_gpio.h` 中，`CachedGpioExpanderComponent` 继承自
  `GpioExpanderInputs<...>`，该模板声明 `bank_t input_[BANKS]{}`，因此 `input_[0]/[1]` 可编译。
- 在 ESPHome `2026.11.3` 的 `cached_gpio_component.h` 中，`CachedGpioExpanderComponent` 仍直接继承旧
  `CachedGpioExpander<T, N>`；其 `cached_gpio.h` 没有 `GpioExpanderInputs`，也没有 `input_` 成员，因此 173/174 行报错。

结论：`feat-aw9523b` 的 HEAD 需要 ESPHome 2026.12.0 或更新版本；作者在 2026.11.3 上拉取到更新后的分支 HEAD，产生编译失败。`esphome clean-all` 不会改变分支 HEAD，因此无效。

### 2.3 仓库内引用观察

`m5stack/esphome-yaml` 当前 main（`5aee91f6`）中有多处 `external_components` 引用 `github://m5stack/esphome@feat-aw9523b`（未固定 commit），其中
`common/stackchan-voice-assistant-base.yaml` 已声明 `min_version: 2026.12.0`，但 `examples/kit/stackchan-bsp.factory.yaml` 与
`examples/kit/cores3-base-bsp.factory.yaml` 仍保留 `min_version: 2026.11.0`。任何在 2026.11.x 上使用该分支的配置都会遇到同一错误。

## 3. 复现与修复路径验证

### 3.1 环境

- macOS arm64 主机；Python 3.13 venv。
- ESPHome `2026.11.3`（安装后 `esphome version` = `Version: 2026.11.3`），其默认 ESP-IDF 5.5.6。
- ESPHome `2026.12.1`（`Version: 2026.12.1`），其默认 ESP-IDF 6.1.1。
- 最小复现配置 `code/test.yaml`：ESP32-S3 devkit，i2c GPIO12/11，`external_components` 拉取 `github://m5stack/esphome@feat-aw9523b` 的 `aw9523b`，配置 `aw9523b` hub 和一个 input pin binary_sensor。

### 3.2 失败复现（ESPHome 2026.11.3 + 分支 HEAD）

命令：`esphome compile test.yaml`，退出码 1。日志见 `evidence/compile-2026.11.3-fail.txt`：

```text
.../aw9523b.cpp: In member function 'bool esphome::aw9523b::AW9523BComponent::read_inputs_()':
.../aw9523b.cpp:173:9: error: 'class esphome::aw9523b::AW9523BComponent' has no member named 'input_'
  173 |   this->input_[0] = p0;
.../aw9523b.cpp:174:9: error: 'class esphome::aw9523b::AW9523BComponent' has no member named 'input_'
  174 |   this->input_[1] = p1;
```

与 issue 报错完全一致，且复现日志中外部组件 `.git` HEAD 确认为 `b71965a7`。

### 3.3 修复路径 A：升级 ESPHome 到 2026.12.1

同一 `test.yaml`（仍使用 `feat-aw9523b` HEAD）在 ESPHome `2026.12.1` 下 `esphome compile` 退出码 0，`Successfully compiled program.`，
RAM 13.9%（47356/341760），Flash 11.0%（201400/1835008），`firmware.factory.bin` 267,056 B，SHA-256
`2aea643b9b33f431a5e230cd8ebc2b38393acfcf46e3ea738b2bc8419e145b55`（`evidence/compile-2026.12.1-pass.txt`）。

### 3.4 修复路径 B：留在 2026.11.3，固定旧 commit

将配置改为 `github://m5stack/esphome@e089874e737a3450c63f8a9ea9349a00c8d6022a`（`code/test-pinned.yaml`），ESPHome `2026.11.3`
下 `esphome compile` 退出码 0，`Successfully compiled program.`，RAM 13.6%（46327/341760），Flash 11.8%（215915/1835008），
`firmware.factory.bin` 281,568 B，SHA-256 `1e9d6930cf4439eaecdf600a28d11fe8fa4d55090923f7f70e2a839cc1ff9af6`
（`evidence/compile-2026.11.3-pinned-pass.txt`）。该 commit 的 `aw9523b.cpp` 仍使用旧的 `input_mask_` 与 `CachedGpioExpander`，与 2026.11.3 的
`gpio_expander` API 匹配。注意短 SHA `e089874e` 会报“无法找到远程引用”，必须使用完整 40 位 SHA。

## 4. 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | FAIL（HEAD + 2026.11.3） / PASS（HEAD + 2026.12.1；旧 commit + 2026.11.3） | 三次真实 `esphome compile` 日志，失败与通过均为 ESP32-S3 ESP-IDF 完整构建 |
| flash | NOT RUN | 未烧录 |
| transport | NOT RUN | 未运行 I2C 通信 |
| device_response | NOT RUN | 未运行 AW9523B 寄存器访问 |
| data_behavior | NOT RUN | 未验证 GPIO/中断/LED |
| visual_or_physical | NOT RUN | 未验证硬件行为 |
| code review | PASS | 已核对分支 commit、两版本 `gpio_expander` 头文件差异与失败行号 |

## 5. 未覆盖项与风险

- 仅验证最小配置，未获取作者 `heating1` 完整配置；但报错行与外部组件源码逐行一致，可确定同一根因。
- 仅验证 `2026.12.1`，未单独验证 `2026.12.0`；只验证 `2026.11.3`，未验证其他 2026.11.x 补丁版本。
- 未做虚拟设备/实机运行时验证：失败发生在编译期，没有固件可导入；通过路径只证明可构建，不证明 AW9523B 外设行为。
- `feat-aw9523b` 是移动分支；后续若继续变动，固定 SHA 方案更稳定；升级 ESPHome 2026.12.1 后仍需跟随分支适配。
- 只读处理：未修改、未推送任何源码仓库，未关闭 issue，只发布一条英文回复。
