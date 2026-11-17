# Reviewer 0.17 常驻更新

切换范围是 Firmware Reviewer，使用发布源码 `22569f70b6121f7eab263cf0364855b228497f79` 和合约 `0.17.0`。以前一版本和既有状态的只读快照为核验基线，确认队列为空后更换 Reviewer 运行文件。配套 Device Service 仍从 `929dbf749e4a8ecd6c469fce8aea44120febd03f` 提供 API `1.84.0`，接口字节与切换前相同。

回读确认 Reviewer 健康，21 项安装文件与固定候选一致，100 条任务及历史内容保留，现有提交设置一致。旧版本文件和前置状态备份保留，未触发回滚。未提交 Burner。 [常驻回读摘要](evidence/reviewer-live-readback.summary.json)

隔离验证使用相同 Reviewer 源码和原生运行时，按受控输入分别采集 GPIO 与 UART。 [隔离原版验证](../../../../../../records/esp-emulator/2026-11-18-native-littlefs-http-diagnostics/followups/2026-11-18-dial-encoder-track-review/README.md)
