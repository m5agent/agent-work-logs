# Tab5 ISP、C6 RFPLL 与 CoreMatrix Wi-Fi发布构建复验

- 日期 `2026-12-11`
- 结果 `PASS`（候选 virtual-device validation，21/21 项通过）
- 类型 `infra_baseline`
- 平台 `57177407ae6b1d32ea655de5a4b64cb8b58e3057`，原生运行时 `b34c768a488760c6a06333d8b2709810839f8e35`
- 构建与运行环境 macOS ARM64，隔离 Device Service，独立 Flash 和租约
- 来源 [#469](https://github.com/m5agent/m5stack-esp-emulator/pull/469) · [#470](https://github.com/m5agent/m5stack-esp-emulator/pull/470) · [#471](https://github.com/m5agent/m5stack-esp-emulator/pull/471)

[报告](report.md) · [运行记录](run.json) · [证据摘要](evidence/virtual-device.summary.json)

真机、物理 RF、浏览器 WASM 来宾执行及完整固件矩阵为 `NOT RUN`。
