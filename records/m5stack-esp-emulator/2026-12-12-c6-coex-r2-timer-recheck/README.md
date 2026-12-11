# NanoC6 COEX R2 定时器分析与回放复验

- 日期 `2026-12-12`
- 结果 `PARTIAL` · virtual-device validation
- 工作类型 `code_change`
- 来源 [esp32sim #74](https://github.com/m5agent/esp32sim/pull/74) 和 [平台 #477](https://github.com/m5agent/m5stack-esp-emulator/pull/477)
- 源码版本 esp32sim `41c7ea68bfca74b43f50042caee1e6791ca6aab3`，平台 `f96379a0047355302ab5f3723134452190dfe940`
- 环境 NanoC6、ESP-IDF v5.5.5、受限虚拟 AP、隔离原生 Device Service 和原生 CLI

固定库、ROM 和来宾 trace 显示，Wi-Fi 驱动通过软件定时器运行时片回调。双栈模式重现 598/600 TX DMA，来宾 RTT 中位数约 10.25 ms，ATT 读取 20/20、通知 50 条。回放将已知的两项偏差报告为 `EXPECTED-FAIL`，原始验收仍为 FAIL。RUNTIME-02 R2 保持 OPEN。

- [分析、复现和回归](report.md)
- [结构化执行状态](run.json)
- [可复查的执行摘要](evidence/results-summary.json)
- [前一轮独立复核](https://github.com/m5agent/agent-work-logs/blob/f315c8b9d3802426abef92644c5354b7285ef50d/records/m5stack-esp-emulator/2026-12-12-c6-coex-r2-independent-review/report.md)

真机、物理 RF、实际源 8 投递和应答、浏览器 R2 来宾及生产部署为 NOT RUN。
