# m5stack/esphome #18 Unit 8Encoder RGB 灯平台评审

- 日期：`2026-12-30`
- 结果：`PASS`（`virtual-device validation` + `host-level test` + `code-level verification`；实机 `NOT RUN`）
- 工作类型：`pr_review`
- 问题来源：https://github.com/m5stack/esphome/pull/18
- 源码版本：`m5stack/esphome @ 57125b0f73998fd0a185ebe0d31957142a3a3149`（PR head），base `feat-unit-8encoder @ a0ee50d78f660ffa436e75ed16c1fbd50924caf5`
- 环境：macOS arm64；CPython 3.13.15；ESPHome 2026.11.0-dev；ESP-IDF 5.5.6；本机 Device Service（`cores3` esp32sim profile + `8encoder` Unit 模型，`port-a`，SDA=GPIO2/SCL=GPIO1，0x41）

## 结论

PR #18 为既有 `m5stack_8encoder` 组件新增 RGB `light` 平台，将通道 1–8 映射到八颗编码器灯、通道 9 映射到拨动开关灯。寄存器偏移、RGB 字节序、通道范围与配置互斥逻辑核对无误；在 CoreS3 虚拟设备挂载 8Encoder Unit 模型实测九路颜色写入、亮度/伽马换算与关灯清零均符合预期。未发现阻塞问题。

## 关键证据

- 协议与代码核对：`evidence/02-protocol-and-code-review.md`（0x70..0x8A 共 9×3 字节，通道 `ch` 写入 `0x70+(ch-1)*3`，R/G/B 大端顺序与官方 UIFlow2 驱动一致）。
- 配置校验：`evidence/03-config-validation.md`（探针配置通过；通道 0、通道 10、缺少 channel、同 hub 重复通道均被拒绝）。
- host 检查与构建：`evidence/04-static-checks.txt`、`evidence/05-build-summary.txt`（pytest 51 passed；C++ 单测 2 passed；ruff、ruff format、ci-custom、clang-format 通过；esp32-idf 组件 config runner 1 passed；CoreS3 完整固件编译成功，factory.bin 320272 bytes，SHA256 `a2dbf03a66e5102a9c5b18c95ffe091d70b4b94fcd6bfa198ec90aa88fde9bae`）。
- 虚拟设备：`evidence/06-session-serial.log`、`evidence/07-virtual-device-summary.md`（9 路分别写入红/绿/蓝/黄/青/品红/白/半亮度白/橙红后回读为 `FF0000/00FF00/0000FF/FFFF00/00FFFF/FF00FF/FFFFFF/242424/FF0500`；关闭通道 1 与 9 后回读 `000000`，通道 2 保持 `00FF00`）。
- CI 归因：`evidence/08-ci-triage.md`（组件批次测试 `1 passed, 0 failed`，作业失败仅因后置 `ccache: command not found`；与本 PR 相关的 clang-tidy/构建/pytest 用例均通过；其余失败为 base 既有问题或仓库密钥/下载问题）。

## 文件

- `report.md`：完整评审报告
- `run.json`：结构化记录
- `evidence/`：PR 元数据、协议核对、配置/静态检查、构建摘要、串口日志、虚拟设备摘要与 CI 归因
- `code/`：可重建的 CoreS3 探针配置、负例配置、配置校验日志、会话运行脚本与注入参数

## 未覆盖项

- 无实体 Unit 8Encoder：`hardware validation` `NOT RUN`；WS2812C 光学/亮度、I²C 实际波形、供电与热行为均未验证。
- esp32sim Unit 的输入在会话创建时固定；本次通过 guest I²C 回读验证 RGB 寄存器，未做外部控制器实时修改灯色。
- I²C 写失败告警分支（`write_register` 返回错误）仅代码级核对，未在虚拟设备注入总线失败。
- 本地未全量复跑 clang-tidy；依据公开 CI 日志核对本 PR 相关目标通过、RP2 失败为工具链下载 503。
