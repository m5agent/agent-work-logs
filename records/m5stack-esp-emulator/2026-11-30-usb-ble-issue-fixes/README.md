# esp32sim 上的 StickADV、Tab5 与 Star Touchpad

- 日期为 2026-11-30（UTC+08:00）。
- 工作类型为 issue 和 code change，应用验收结果为 `PASS`。
- 问题来源为 [#278](https://github.com/m5agent/m5stack-esp-emulator/issues/278)、[#226](https://github.com/m5agent/m5stack-esp-emulator/issues/226) 和 [#293](https://github.com/m5agent/m5stack-esp-emulator/issues/293)。
- fork 基线为 `c725503807a458cb817bfe980c787e9f6b15fa3d`，候选为 `841274a0a78327b6165759decb61d32b5dce2412`。
- 环境为原生 esp32sim Device Service 会话。使用 Cardputer-ADV、Tab5（GT911 和 ST7123）及 StopWatch 虚拟板型。服务源码为 `07171370aeaf49c2e96bf12b666a7a626830cf13`。

两份 StickADV 原版输入都显示应用标题界面。Tab5 的 Maker Fighter 通过虚拟手柄进入菜单和选人页。M5TabOS 通过 P4 AES DMA 等待点并显示首次运行向导。Star Touchpad 通过 RWIP 唤醒后显示主页，虚拟点按改变灵敏度并进入触控板视图。

[报告](report.md)包括 Flash 布局、USB 事务、阻塞定位和复现步骤。[结构化记录](run.json)与[证据摘要](evidence/)绑定固件、可执行文件、板型、输入和帧缓冲。fork 候选已推送供协调方合入。回归使用的替代镜像和探针及其覆盖情况在报告中列明。实机和浏览器内的原版应用复测为 `NOT RUN`。
