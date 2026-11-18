# Tab5 BMI270 常驻部署与回读

- 日期 `2026-11-18`
- 结果 `PASS`，范围为常驻部署及回读
- 工作类型 `service_debug`
- 对应问题 [Tab5 UIFlow2 原版启动 #188](https://github.com/m5agent/m5stack-esp-emulator/issues/188)
- 部署源码 [13df3b8a7ab197df14f57d2ca8bc58919a7eb666](https://github.com/m5agent/m5stack-esp-emulator/tree/13df3b8a7ab197df14f57d2ca8bc58919a7eb666)
- 环境为本机工作台、审核设备服务与 Firmware Reviewer

## 结论

两套 Device Service 已切换并完成回读。工作台 52 个、审核设备服务 90 个会话历史保持一致，Reviewer 的 109 个既有任务历史保持一致且 worker 就绪。两套设备服务均接受租约，回读时无活动会话或租约。

## 关键证据

- Device Service 1.89.0 的 OpenAPI 与文档字节匹配。Reviewer 0.21.0 的冻结 OpenAPI 工件和运行文件已回读。
- Tab5 的两种 Part 绑定回读一致。原版 UIFlow2 v2.5.4 通过固定的规范化固件哈希在 ST7123 上精确准入。
- 2,178 个已部署的浏览器静态资源已回读。固件离线启动和触摸来自独立虚拟设备验证。

## 文件

- [完整报告](report.md)
- [结构化记录](run.json)
- [脱敏部署回执](evidence/final-live-readback.summary.json)
- 本记录的部署回读不需要补丁或可重建工程。

## 未覆盖项

本次常驻回读未启动来宾，未执行浏览器来宾、联网、云端配对或真机测试。未提交 Burner。
