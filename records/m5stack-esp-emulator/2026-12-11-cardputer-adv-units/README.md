# Cardputer-ADV PORT.CUSTOM 首批 Unit

- 日期 `2026-12-11`
- 结果 `PARTIAL`
- 工作类型 `code_change`
- 任务来源 [API-01-ADV-UNIT，2026-12-11 P0 派工计划第 2 项](../../../README.md)
- 环境 arm64 macOS 上的 esp32sim 原生运行时与隔离 Device Service；固件为官方 UIFlow2 v2.5.5 Cardputer-ADV
- 源码、固件、ROM 和执行产物身份见 [run.json](run.json)

## 结论

官方 v2.5.5 固件和自带 Unit 驱动在 Cardputer-ADV 的 PORT.CUSTOM
（HY2.0-4P，SDA G2 / SCL G1，I2C0）上完成 Joystick2、ENV III、ToF4M
和 CardKB v1.1 两组注入状态的真实控制器读写、错地址 NACK 和来宾
帧变化，并通过 Device Service 的 `units` 选项接入。首批四个 Unit
判 PASS，虚拟设备验证层成立。

首轮以 `readfrom(0x60, 1)` 作错地址负控时，CardKB 会话两次在扫描
到 `0x5f` 的 ACK 探测完成时 `StoreProhibited`。评审复核发现这是
两层原因叠加：原版 ESP-IDF v5.5.5 `i2c_master` 留下残留读状态
（上游 `83b6b876` 已修），以及 esp32sim 的 I²C 主控在 ACK 校验
失败后没有按 ESP32-S3 TRM §27.4.9 生成 STOP、因而缺少该 STOP 的
`TRANS_COMPLETE`（§27.6）。模型缺口已在 fork `1f556777` 修复，
同一原版固件的“错地址读 → CardKBUnit 扫描”重放转为 PASS。带
上游修复的固件与真机复现仍为 `NOT RUN`，整条记录保持 `PARTIAL`。

[报告](report.md) · [逐会话摘要](evidence/summary.json) · [运行时 PR #72](https://github.com/m5agent/esp32sim/pull/72) · [平台 PR #475](https://github.com/m5agent/m5stack-esp-emulator/pull/475)

## 关键证据

- 运行时：fork `ec58826c8330997f28b0d880a8f8d42f4a928659` 上完成首轮，
  评审修正后合并为 `34b906aac13746f58440e2ad27d3a2b67a12da5c`
  （标签 `m5-milestone-adv-units-20261211`），二进制
  `73e4d539f14bfb5aa8bf14498a9d0f5b609f033dc06f3db2b4a64913deb7c9c6`，
  S3 ROM `c0ce0f338d1de1bdc6efbef1591779a2a42c1ab7d759d3c6ae8ae63a7dd34cfd`。
- 固件：下载 SHA-256 `4aec480e7253d11447dec99df56e60e1d79133cf7fc5ca3424357a67e738a0e7`，
  规范化 Flash `c3802c073f0549606bf7f4610cbfbb0c86d0effa4311477923d9ccf2d7baa81c`，
  live-program bootstrap 后
  `5dd3dd2128f7d60a5a9191f5237fdf13e82ae8ba7d1165c1c5c01ce70b89f055`。
- 合并：运行时 PR #72 → `34b906aa`（标签 `m5-milestone-adv-units-20261211`），
  平台 PR #475 → `c3e3587f`，CI `platform-contracts` 与
  `network-namespace-policy` 通过。
- 十个会话在最终运行时上复跑：四个 Unit 各两组输入（PASS），一个
  无 Unit 会话五个地址全 NACK（PASS），以及“错地址读 → 驱动扫描”
  重放（PASS，键码 65、版本 1，无复位）。
- 首轮两个 CardKB FAIL 的会话、程序、串口与 ZIP 摘要保留，
  PC `0x4214edeb`、EXCVADDR `0x00200002`，作为模型缺口修复前的历史。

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
