# 本地页面四款模型可见性修复

- 日期为 `2026-11-11`。
- 结果为 `PASS`，范围是原本地页面的模型导航和可视化入口。
- 工作类型为 `service_debug`。
- 问题来自用户反馈，现有本地页面无法看到四款新增设备。
- 源码仓库为 `m5agent/m5stack-esp-emulator`，原服务目录从 `5f15d1f824958829f7d62648a5efbfe5fcee2edb` 快进到 `04935b2f9ec5d4402742ea64ea8a98a47385a2ac`。
- 环境为现有用户本地服务，只读 HTTP 回读和原 URL 的 CUA 页面检查，端点和宿主路径已移除。

## 结论

运行中的静态服务读取旧源码目录。对该干净目录执行快进后，Cardputer、PaperS3、PaperDIY 和 CoreMatrix 均出现在设备导航中。选中的原版 Cardputer 模型 canvas 存在，没有错误横幅。五项 HTTP 静态资产与当前源码文件逐字一致。

原服务进程和启动时间连续，已有六条停止会话历史保留，活动会话为零。内存中的设备规格仍为旧的 33 项，浏览器 WASM 执行关闭。

## 关键证据

- [完整报告](report.md)记录原因、修复与边界。
- [结构化执行](run.json)列出各层状态。
- [脱敏证据摘要](evidence/serving-root-repair-summary.json)记录前后资产摘要、HTTP 回读、浏览器观察与原服务连续性。
- 不适用修复 patch 或新构建，本次复用已存在的主线提交。

## 未覆盖项

新增四款设备的本地固件运行、native QEMU 和 browser-WASM 客体执行均为 `NOT RUN`。本条不构成其固件执行能力验收。
