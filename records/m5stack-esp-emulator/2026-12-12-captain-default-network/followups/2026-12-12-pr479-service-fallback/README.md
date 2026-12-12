# PR #479 复核修复与虚拟设备复验

- 日期：`2026-12-12`
- 结果：`PASS`（virtual-device validation）
- 工作类型：`code_change`
- 问题来源：[PR #479 独立复核](../2026-12-12-pr479-independent-review/report.md)
- 源码版本：上一轮 `4190028f7bf62f55cfef6af1c96c7dca88b7e82e`，修复版见执行记录
- 环境：隔离 Device Service 候选、常驻版本对应的原生 esp32sim 与浏览器 WASM 资产

Auto 在会话创建前失联时切到同一固定镜像的浏览器执行，并提示无服务端联网。
已分配租约的收据失联时保留创建意图，用户重试停止可确认并回收原租约。
健康原生、显式浏览器和并发上限均完成复验。

- [复现、观测与测试](report.md)
- [结构化执行记录](run.json)
- [固件、运行时、帧与证据哈希](evidence/summary.json)
