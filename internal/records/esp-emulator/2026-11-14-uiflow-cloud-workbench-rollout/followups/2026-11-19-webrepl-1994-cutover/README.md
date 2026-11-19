# Device Service 1.99.4 常驻切换与首次回滚

- **日期** 2026-11-19（UTC+08:00）
- **结果** 第二轮常驻回读 PASS。保留第一轮失败和回滚 PASS。
- **工作类型** service_debug
- **来源** [既有工作台交付](../../report.md) · [本轮公开的原版抓包回放](https://github.com/m5agent/agent-work-logs/blob/6b9273681772d6c9ca2a826d632bb72a603d4b99/records/esp-emulator/2026-11-14-uiflow-cloud-websocket/followups/2026-11-19-webrepl-close-observation/report.md)
- **源码** Device Service 2e4ecb1037e38a3d5ce47864aa0cfd54b8c2b858，Reviewer 883ccf08d8ef3f9afd111199974e57c08b09a1fd
- **环境** macOS 上的两个 Device Service 角色、Reviewer 及受管 Linux 实例

## 结论

工作台和审核用 Device Service 已通过 1.99.4 的实际接口及资产回读。审核历史、原会话和 Linux 的 Core2 与 ADV 配置保持一致。

## 文件

- [报告](report.md)
- [结构化执行记录](run.json)
- [第一次失败与回滚](evidence/first-attempt-rollback-summary.json)
- [常驻 API 与资产回读](evidence/resident-api-readback-summary.json)
- [可重建缓存清理](evidence/scoped-build-cache-reclaim-summary.json)

## 未覆盖项

本记录是常驻运维验收。新来宾、授权云端长连接、物理硬件、远程代码执行及 Burner 提交均未执行。
