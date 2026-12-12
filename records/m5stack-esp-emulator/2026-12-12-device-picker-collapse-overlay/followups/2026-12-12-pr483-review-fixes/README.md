# PR #483 设备选择器复核修正

- 日期 `2026-12-12`
- 结果 **PASS**（virtual-device validation）
- 工作类型 `code_change`
- 问题来源 [PR #483](https://github.com/m5agent/m5stack-esp-emulator/pull/483)
- 源码 `587cc0a3fadc135c7fa9b7e649b66f4420f3be46`，复核基线 `d65d087f50881f436a5620176b959b75c07a4f1a`
- 环境为独立 Device Service、Chromium 和原生 esp32sim

## 结论

CoreS3 停止请求返回 503 时，选择器内显示告警和「重试」，原租约及选择继续保留。重试确认停止后才切换到 Chain Captain。搜索框内按一次 Esc 即关闭弹窗，串口日志内的 / 不触发选择器，关闭弹窗时焦点回到可见的更换按钮。

## 证据

- 1440×900、1280×800、1024×768、390×844 均无横向溢出。
- Chain Captain Auto 经原生 Device Service 运行。控制器读回 DHCP ACK 和 DNS 应答，来宾屏显示 `Service Online`。
- [复现与验证命令](report.md) · [结构化运行记录](run.json) · [脱敏证据摘要](evidence/replay-summary.json)

## 未覆盖项

实机、浏览器 WASM 来宾及全设备运行矩阵为 NOT RUN。本次复验使用原生 Device Service 路径，覆盖相关型号和交互。
