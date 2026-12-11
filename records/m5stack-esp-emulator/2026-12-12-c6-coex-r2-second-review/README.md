# NanoC6 COEX R2 第二次独立复核

| 项目 | 内容 |
| --- | --- |
| 日期 | 2026-12-12 |
| 工作类型 | PR 复核 |
| 结果 | PARTIAL（virtual-device validation） |
| 评审对象 | [esp32sim #74](https://github.com/m5agent/esp32sim/pull/74) 与 [平台 #477](https://github.com/m5agent/m5stack-esp-emulator/pull/477) |
| 核对的源码 | fork `f5f8f84fbffa2a1655a1816740081949a58a025a`，平台 `310b228fd6d6d980707c156f70aba8bed00633b0` |
| 执行环境 | macOS arm64，隔离 Device Service 原生运行时，NanoC6 和 Tab5 |

双栈负载仍缺尾部两个 TX DMA 事务，两个严格门槛为 FAIL。Wi-Fi 软件时片定时器在来宾选定的期限运行，时片之间可见软件发送排队。RUNTIME-02 R2 保持 OPEN。

Fork 合并提交 `97e7279cff7cd802bd469f2a207a80d252a8adba`，标签 `m5-milestone-c6-coex-trace-20261212`。平台合并提交 `8625f05da9f773eee2b310dafb075a540f759b0c`，运行时锁指向该 fork 合并提交。

- [报告](report.md)
- [结构化记录](run.json)
- [Device Service 摘要](evidence/service-summary.json)
- [SYSTIMER 事件摘要](evidence/systimer-summary.json)
- [同序号 TX 位移摘要](evidence/tx-shift-summary.json)

真机、物理 RF、硬件 grant/release 和浏览器 R2 来宾未执行。
