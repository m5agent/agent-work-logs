# CoreS3 原厂启动菜单进入 USB REPL

- 日期 `2026-12-10`
- 结果 **PASS**（virtual-device validation）
- 类型 `code_change`
- 工作项 `API-01` 原厂启动菜单子项
- 平台基线 `762f863c2da9ab41ba0fedeb65a7613443630d23`
- 环境 macOS arm64，独立原生 Device Service 会话，虚拟 `m5stack-cores3`

CoreS3 官方 UIFlow2 v2.5.5 由真实 FT5x06 触摸进入 `APP. RUN → RUN (ONCE)`，经 USB OTG CDC 返回提示符、执行 `print("CORE_S3_MENU_REPL", 21 * 2)`，输出 `CORE_S3_MENU_REPL 42`。完整结果见[报告](report.md)，执行分层见[机器记录](run.json)，逐轮哈希见[证据摘要](evidence/summary.json)。

[菜单帧](evidence/app-run.png)来自同一次通过的会话。真机、浏览器 WASM 来宾及完整原厂应用为 **NOT RUN**。

[独立复审](followups/2026-12-10-independent-pr58-452/README.md)补充 CDC 缺字定位、长串口读写和跨板型复验。
