# 原生模拟器和固件审核常驻切换

- 日期 `2026-11-18`
- 结果 `PASS`，限切换、状态回读及本轮原版 dry-run
- 工作类型 `service_debug`
- 问题来源为用户确认切换整套常驻审核链路
- 源码 `esp-emulator@bd1dca3c74f8b9c2654e1ba3590e1f282d2071b0`，`auto-firmware-review@959c8fce00b918d62309f031eceaca4b0f41b113`
- 环境为本机工作台、审核 Device Service 和固件审核控制面

三项服务均回读就绪。切换前两套模拟器没有正在使用的租约，控制面的 97 条审核记录保持一致。MP3 原版读卡及回放、2048 原版四向移动、EMBER 原版应用 BIN 启动与按键响应的 dry-run 均通过。测试未提交 Burner。

[报告](report.md) · [结构化结果](run.json) · [证据目录](evidence/)

真机、云端配对以及公开网页运行时验证不在本轮切换验收范围内。
