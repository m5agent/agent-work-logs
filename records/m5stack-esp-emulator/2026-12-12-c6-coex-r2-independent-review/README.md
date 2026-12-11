# NanoC6 COEX R2 独立复核

- 日期 `2026-12-12`
- 结果 `PARTIAL` · virtual-device validation
- 工作类型 `pr_review`
- 来源 [esp32sim #74](https://github.com/m5agent/esp32sim/pull/74) 和 [平台 #477](https://github.com/m5agent/m5stack-esp-emulator/pull/477)
- 平台 `ebecb8a25a566475f71f6f23826065c6bdd68437`，esp32sim `64da7b96b7391d624fbf8e124cf9115179173104`
- 环境 NanoC6、ESP-IDF v5.5.5、受限虚拟 AP、独立原生 Device Service

600 个来宾 UDP 提交中只有 598 个到达 TX DMA，固定负载的 TX 验收为 FAIL。
缺失的是末尾两个事务。基线及候选在无中央连接或扫描时均复现同样排队。
两条 PR 保持开放，RUNTIME-02 R2 保持 OPEN。

- [报告](report.md)
- [结构化验收](run.json)
- [脱敏执行摘要](evidence/results-summary.json)

真机时序、物理 RF、COEX 源 8 投递、浏览器 R2 来宾和线上部署为 NOT RUN。
