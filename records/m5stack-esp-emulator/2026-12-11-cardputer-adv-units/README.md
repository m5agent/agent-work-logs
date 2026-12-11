# Cardputer-ADV PORT.CUSTOM 首批 Unit

- 日期 `2026-12-11`
- 结果 `PARTIAL`
- 工作类型 `code_change`
- 任务来源 [API-01-ADV-UNIT，2026-12-11 P0 派工计划第 2 项](../../../../README.md)
- 环境 arm64 macOS 上的 esp32sim 原生运行时与隔离 Device Service；固件为官方 UIFlow2 v2.5.5 Cardputer-ADV
- 源码、固件、ROM 和执行产物身份见 [run.json](run.json)

## 结论

官方 v2.5.5 固件和自带 Unit 驱动在 Cardputer-ADV 的 PORT.CUSTOM
（HY2.0-4P，SDA G2 / SCL G1，I2C0）上完成 Joystick2、ENV III、ToF4M
和 CardKB v1.1 两组注入状态的真实控制器读写、错地址 NACK 和来宾
帧变化，并通过 Device Service 的 `units` 选项接入。首批四个 Unit
判 PASS，虚拟设备验证层成立。

首轮以 `readfrom(0x60, 1)` 作错地址负控时，CardKB 会话两次在扫描
到 `0x5f` 的 ACK 探测完成时 `StoreProhibited`。根因是 stock
ESP-IDF v5.5.5 `i2c_master` 的残留读状态，上游已在 `83b6b876`
修复；不是运行时模型缺口。该 FAIL 保留，带修复固件的复跑和真机
重现为 `NOT RUN`，因此整条记录为 `PARTIAL`。

[报告](report.md) · [逐会话摘要](evidence/summary.json) · [运行时 PR #72](https://github.com/m5agent/esp32sim/pull/72) · [平台 PR #475](https://github.com/m5agent/m5stack-esp-emulator/pull/475)

## 关键证据

- 运行时：fork `ec58826c8330997f28b0d880a8f8d42f4a928659`（重排到 `m5/main` `b34c768a`），二进制
  `77778eb238364956bdc700a7c9e55c9bb7218ba7248bb99570ea6df1971765eb`，
  S3 ROM `c0ce0f338d1de1bdc6efbef1591779a2a42c1ab7d759d3c6ae8ae63a7dd34cfd`。
- 固件：下载 SHA-256 `4aec480e7253d11447dec99df56e60e1d79133cf7fc5ca3424357a67e738a0e7`，
  规范化 Flash `c3802c073f0549606bf7f4610cbfbb0c86d0effa4311477923d9ccf2d7baa81c`，
  live-program bootstrap 后
  `5dd3dd2128f7d60a5a9191f5237fdf13e82ae8ba7d1165c1c5c01ce70b89f055`。
- 九个独立会话：四个 Unit 各两组输入（PASS），一个无 Unit 会话
  五个地址全 NACK（PASS），逐会话串口标记、控制器地址/数据字节、
  240×135 帧摘要、ZIP 与 `purge=0` 释放收据见摘要。
- 首轮两个 CardKB FAIL 的会话、程序、串口与 ZIP 摘要保留，
  PC `0x4214edeb`、EXCVADDR `0x00200002`。

## 文件

- `report.md`：完整报告
- `run.json`：结构化记录
- `evidence/summary.json`：与平台证据相同的逐会话摘要副本
- `patches/`：不适用（运行时无改动）

## 未覆盖项

- 真机、电气/光学特性、实时 Unit 输入和物理热插拔。
- 浏览器 WASM 来宾。
- 携带上游 `83b6b876` 修复的正式固件复跑。
- 其余 Unit 类型（首批只覆盖已有模型且有官方示例的四种）。
