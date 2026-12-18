# M5Unified #470 M5Roller72 板级支持复核

- 日期：`2026-12-18`
- 结果：`PARTIAL`（code-level verification + host-level build；无 Roller72 实机或虚拟设备 profile，运行时行为 NOT RUN）
- 工作类型：`pr_review`
- 问题来源：https://github.com/m5stack/M5Unified/pull/470（作者 `zhenquan-yao`，英文，复核开始时 OPEN、0 条评论/0 条 review）
- 源码版本：`m5stack/M5Unified` base `f1a571ffcd63816153c429d3d3711f63ff7e9334`，PR head `6575b0912136658b37dab9b82579796a21a4bbe7`
- 关联：配套 https://github.com/m5stack/M5GFX/pull/471（head `330dfd810bc5ba4a5b746b14d013a9e1753352e4`，2026-12-18 复核期间已重新打开）
- 环境：macOS arm64；`arduino-cli 1.6.0`，Arduino-ESP32 `3.3.13`；本机 Device Service 设备列表 45 个 profile，无 `roller72`；esp-emulator 源码无 Roller72 模型

## 结论

PR 是 M5Roller72 的 M5Unified 板级支持，改动与描述基本一致，但存在一处需要在合并前处理/确认的代码级问题，以及一个合并顺序依赖：

1. **深睡管脚保持写法无效（代码级问题）**：`_roller72DeepSleep()` 只调用了 `gpio_deep_sleep_hold_en()`（`src/utility/Power_Class.inl:2563`），没有对任何管脚调用 `gpio_hold_en()`。ESP-IDF GPIO 文档明确说明 `gpio_deep_sleep_hold_en()` 仅对已通过 `gpio_hold_en()` 使能保持的数字管脚生效；本 PR 全文没有 `gpio_hold_en()` 调用，因此 G33 电机供电、G48 光耦、G11 RS485、G7 背光、G45 LCD、G21 Grove、G47 VSYS 与 G17 充电使能并不会在深睡期间按注释描述被锁存。特别是 G7 为 active-low 背光栅极、G17 为充电使能，浮空状态依赖板级外围；请作者改为对需要保持的管脚调用 `gpio_hold_en()`（并注意唤醒后需在重新配置前释放；当前 `M5.begin()` 先跑 `Display.init()`，`Power.begin()` 在后），或明确说明设计依赖板级默认上下拉并修正注释。
2. **合并依赖 M5GFX #471**：`board_t::board_M5Roller72` 只在 M5GFX #471 中新增（`src/lgfx/boards.hpp`）。使用 M5GFX #471 head 时，本 PR 的 ESP32-S3 / ESP32-C3 / ESP32 Arduino 构建均通过；对当前 M5GFX develop，S3 类 CI 构建因 `board_M5Roller72` 未定义而失败（PR CI 中 3 个 S3 job fail），需先合并 M5GFX #471 或同步合并。
3. **其余代码路径**：按钮/ADC 遮罩、内部 I2C 引脚表、电池/充电/扩展输出/深睡当前量 API、INA226 兼容配置与 BMI270 motion interrupt 寄存器路径在代码层面自洽；未发现其他阻塞问题。
4. **文档小项**：README 的 ESP32-S3 Supported devices 列表未加入 `M5Roller72`（#469 曾有该行，本 PR 更新后缺失）；M5GFX README 已有条目。

结论覆盖到 code-level verification 与 host-level build；运行时的深睡/唤醒/充电/电量/背光/IMU 动作均为 NOT RUN。

## 关键证据

- 构建或运行：`arduino-cli compile` 使用 M5Unified PR head + M5GFX PR #471 head，ESP32-S3、ESP32-C3、ESP32 目标均通过；`check_inl_sources.py` 输出 `39 files included directly, 40 reachable, 40 *.inl under src; OK`。
- 产物或部署：无部署；补丁对 base `f1a571f` `git apply --check` 通过。
- 实机或服务执行：无 M5Roller72 实机；Device Service 实时列表无 `roller72` profile，无法创建虚拟设备；esp-emulator 无 Roller72 模型。
- 日志、测量或协议：构建日志与 CI 失败日志见 `evidence/`；CI 失败原因均为 `board_M5Roller72` 不在当前 M5GFX develop 的 `board_t` 中。

## 文件

- `report.md`：完整报告
- `run.json`：结构化记录
- `evidence/build.txt`：三目标构建结果与环境
- `evidence/source-check.txt`：源码范围与单编译单元一致性检查
- `evidence/ci-arduino-s3-fail.log`、`evidence/ci-idf-s3-fail.log`：PR CI S3 job 失败日志
- `patches/0001-pr470.diff`：PR 完整 diff（相对 base `f1a571f`）
- `code/m5u470.ino`：本机最小编译探针

## 未覆盖项

- `hardware validation`：NOT RUN。本机无 M5Roller72 实机；按钮、显示方向/背光、充电与电量、INA226、BMI270 motion wake、深睡保持与唤醒均未实测。
- `virtual-device validation`：NOT RUN。Device Service 45 个 profile 中没有 `roller72`；esp-emulator 没有 Roller72 板级/外设模型，无法用虚拟设备构建运行最小 sketch。
- 深睡保持修复后的唤醒时序、G7/G17 外围电平与板级上下拉：NOT RUN，需原理图或实机确认。
- M5GFX #471 的显示检测与构造行为：仅沿用同仓库 M5GFX #471 复核记录，不在本记录重复运行。

## 交付

- 只读评审：未修改上游 PR 分支，未关闭 PR，未 push 代码。
- GitHub 评论（英文，唯一一条）：https://github.com/m5stack/M5Unified/pull/470#issuecomment-7839008067
- PR 保持 `OPEN`。
