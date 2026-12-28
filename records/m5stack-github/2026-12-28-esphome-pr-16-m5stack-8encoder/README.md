# m5stack/esphome #16 Unit 8Encoder 组件新增评审

- 日期：`2026-12-28`
- 结果：`PASS`（`virtual-device validation` + `host-level test` + `code-level verification`；实机 `NOT RUN`）
- 工作类型：`pr_review`
- 问题来源：https://github.com/m5stack/esphome/pull/16
- 已发布回复：https://github.com/m5stack/esphome/pull/16#issuecomment-8136642008
- 源码版本：`m5stack/esphome @ ed45c00dc0db8e776b770b846ebc660c484bd737`（PR head），base `m5-dev @ e373ddcfe19e00bdc3915162489988971fc1f1ae`
- 环境：macOS arm64；CPython 3.13.15；ESPHome 2026.11.0-dev；ESP-IDF 5.5.6；本机 Device Service（`cores3` esp32sim profile + `8encoder` Unit 模型，`port-a`，SDA=GPIO2/SCL=GPIO1，0x41）

## 结论

PR #16 新增 `m5stack_8encoder` 组件，读取 M5Stack Unit 8Encoder（U153）的 8 路旋转编码器、8 路按键和 1 路拨动开关。未发现阻塞问题。

寄存器映射、字节序与极性同官方 UIFlow2 `unit/encoder8.py` 驱动及 Device Service Unit 模型一致：0x00..0x1F 为 8 路 int32 LE 计数器，0x50..0x57 为低有效按键（0=按下），0x60 为拨动开关，0xFE 为固件版本；寄存器选择后先 STOP 再读。组件用绝对计数器差值计算步进，处理 32 位回绕、上下限裁剪、读取失败后重建基线；schema 校验通道 1–8、范围与重复 channel/button/switch。

在 CoreS3 虚拟设备（esp32sim）挂载 8Encoder Unit 模型实测：固件版本 1 正确识别；两组会话验证按键低有效（`10101010` / `01010101`）与开关 ON/OFF（`sw=1` / `sw=0`）；写入新计数器后 8 路步进输出 `5 / -10 / 1 / -1 / 100 / -100 / 无变化 / 1`，覆盖正负增量、INT32 边界回绕和 min/max 裁剪。配置校验、37 项 schema pytest、2 项 C++ 单测、esp32-idf 组件配置/构建和完整固件编译均通过。

## 关键证据

- 协议对照：`evidence/02-protocol-crosscheck.md`。
- 配置校验：`evidence/03-config-valid.log`（PR 示例、无 hub id 的文档示例通过；重复 channel 被拒绝）。
- host 检查与构建：`evidence/04-static-checks.txt`、`evidence/05-build-summary.txt`（pytest 37 passed、C++ 2 passed、ruff、组件 config runner 1 passed、factory.bin 312912 bytes，SHA256 `44b2be6deacd99cb61fc35815b548dd764a2880c11b0da51e2251370d90ea13a`）。
- 虚拟设备：`evidence/06-session-a-serial.log`、`evidence/07-session-b-serial.log`、`evidence/08-virtual-device-summary.md`。
- CI 归因：`evidence/09-ci-triage.md`（组件批次验证 `1 passed, 0 failed`，作业失败在后置 `ccache: command not found`；其余失败为 base 既有文件、`xiao_ble` 下游清单或仓库密钥配置问题，日志中无本组件失败）。

## 文件

- `report.md`：完整评审报告
- `run.json`：结构化记录
- `evidence/`：PR 元数据、协议核对、配置/静态检查、构建摘要、两会话串口日志、虚拟设备摘要与 CI 归因
- `code/`：可重建的 CoreS3 探针 YAML、会话运行脚本与注入参数

## 未覆盖项

- 无实体 Unit：`hardware validation` `NOT RUN`；编码器机械手感/电气消抖、按键与拨动开关物理时序、I²C 实际波形、掉电恢复均未验证。
- esp32sim 的 Unit 输入固定于会话创建；按钮/开关使用创建时 fixture，计数器变化由探针固件经 guest I²C 写入模型寄存器触发，未做外部控制器实时边沿注入。
- 组件不控制 9 颗 RGB LED（PR 明确声明，未作为缺陷）；RGB 寄存器未虚拟验证。
- 读取失败/恢复、寄存器非法值 >1 的告警分支仅代码级核对，未在虚拟设备注入失败总线或非法值。
- 本地无 `clang-format` 可执行文件，未单独运行；CI lint 作业因全仓既有文件被 prek 改写而失败，输出中没有 `m5stack_8encoder` 路径。
