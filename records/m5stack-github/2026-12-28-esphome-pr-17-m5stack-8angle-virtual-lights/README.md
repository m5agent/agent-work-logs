# m5stack/esphome #17 Unit 8Angle 旋钮虚拟灯评审

- 日期：`2026-12-28`
- 结果：`PARTIAL`（`virtual-device validation` + `host-level test` + `code-level verification` 通过；发现 1 项本 PR 引入的 CI 阻塞项需修复；实机 `NOT RUN`）
- 工作类型：`pr_review`
- 问题来源：https://github.com/m5stack/esphome/pull/17
- 已发布回复：https://github.com/m5stack/esphome/pull/17#issuecomment-8136832579
- 源码版本：`m5stack/esphome @ 33899011c468870c6a5b0b08a1208966fd8c192f`（PR head），base `m5-dev @ e373ddcfe19e00bdc3915162489988971fc1f1ae`
- 环境：macOS arm64；CPython 3.13.15；ESPHome 2026.11.0-dev；ESP-IDF 5.5.6；本机 Device Service（`cores3` esp32sim profile + `8angle` Unit 模型，`port-a`，SDA=GPIO2/SCL=GPIO1，0x43）

## 结论

PR #17 为既有 `m5stack_8angle` 组件增加可选的 8 路旋钮虚拟灯（brightness-only），默认 RGB 灯类型保持不变。功能实现与配置逻辑经代码核对、主机单测、构建和虚拟设备运行验证，未发现功能性阻塞缺陷；但本 PR 新增的 C++ 测试文件导致 `Run script/clang-tidy for ESP32 IDF` CI 作业失败，发布英文回复建议作者在测试文件包含头文件前显式定义 `USE_M5STACK_8ANGLE_VIRTUAL_LIGHTS`（仓库中已有同类测试写法），修复后可合并。

## 关键证据

- 协议与代码核对：`evidence/02-code-review.md`（0x43 寄存器路径、ADC12 小端读取、亮度公式、开关优先、淡出强制关闭、配置互斥）。
- 配置校验：`evidence/03-config-validation.md`（探针配置通过；无虚拟灯、RGB/传感器冲突、重复通道、缺少 `virtual_lights` 五类负例按预期拒绝）。
- host 检查与构建：`evidence/04-static-checks.txt`、`evidence/05-build-summary.txt`（ruff、ci-custom、clang-format 通过；C++ 单测 2 passed；三目标组件 config runner 均 1 passed；完整 CoreS3 固件编译通过，factory.bin 320080 bytes，SHA256 `60ff5a61550fff24b887787bb2649cee69191f8a8451a6ab89e143e8f3e24be4`）。
- 虚拟设备：`evidence/06-session-on-serial.log`、`evidence/07-session-off-serial.log`、`evidence/08-virtual-device-summary.md`（开关 ON 时 8 路亮度 `0/25/50/75/100/67/33/17%`，远程 0.37 亮度在物理输入不变时保持；开关 OFF 时远程 `turn_on` 被拒绝，remote/current 均保持 off；RGB 寄存器回读保持 `00000000`）。
- CI 归因：`evidence/09-ci-triage.md`（PR 相关失败为 clang-tidy 测试文件宏未定义；组件批次编译 `componenttestesp32idf: OK`，仅后置 `ccache: command not found`；其余失败日志无本组件引用）。

## 文件

- `report.md`：完整评审报告
- `run.json`：结构化记录
- `evidence/`：PR 元数据、代码核对、配置验证、静态检查、构建摘要、两会话串口日志、虚拟设备摘要与 CI 归因
- `code/`：可重建的 CoreS3 探针 YAML、负例 YAML、会话运行脚本与注入参数

## 未覆盖项

- 无实体 Unit 8Angle：`hardware validation` `NOT RUN`；电位器机械/线性度、拨动开关消抖、I²C 实际波形、SK6812 光学与功耗未验证。
- esp32sim 的 Unit 输入固定于会话创建；未能注入实时旋钮/开关边沿。
- I2C 读失败/重试恢复、非法开关/ADC 值分支无法通过虚拟 Unit fixture 注入，仅由 host C++ 单测覆盖。
- 未覆盖 `clang-tidy` 本地全量复跑（已从公开 CI 日志定位并引用错误行号）。
