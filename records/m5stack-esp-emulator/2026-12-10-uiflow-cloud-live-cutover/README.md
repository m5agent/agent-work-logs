# UIFlow2 云端出站常驻服务切换

- 日期 `2026-12-10`
- 结果 `PASS`（常驻切换与只读复核），物理硬件 `NOT RUN`
- 工作类型 `deployment`
- 平台 `241cb863339f0b4d42d83ce81bcd3ddaa21db4f4`（PR #448 + #449 合并链）
- 运行时 `c0c305c5e49be0c9373cfb7cb7ca08bc4396a620`

把常驻的 Device Service（8787）、固件复核 Device Service（18853/18787）和局域网网关
（LAN 8787、HTTPS 18788、18787）切换到包含 C6 BLE 链路层加密与 UIFlow2 受限云端出站的
发布包：官方 UIFlow2 镜像默认连上 `uiflow2.m5stack.com:1883`（WebREPL 镜像另加 `:80`），
非官方镜像仍退回仅本地受限 AP。候选先在代理端口独立验证，再在三个常驻监听器空闲时切换；
本次第一次应用即成功。

- [执行报告](report.md)
- [结构化记录](run.json)
- [候选检查摘要](evidence/candidate-check-summary.json)
- [切换摘要](evidence/cutover-summary.json)
- [切换后只读复核](evidence/verify-live.json)
- [发布包清单](evidence/release-manifest.json)
- [清理与引用审计](evidence/cleanup-summary.json)

## 关键结论

| 项 | 值 |
| --- | --- |
| 新发布包 | `241cb863…-native-20261210-uiflow-cloud` |
| 切换前常驻包 | `f3f88f2e…-native-20261210-default-wifi` |
| 回滚 | 新发布包内 `sh rollback-command.txt`，恢复切换前启动器 |
| 站点清单 SHA-256 | `b1d5e3334cfc8236b1b988125d32135a931ddcc36a057eca2e2fd7ed8c2da5ce` |
| 浏览器 WASM SHA-256 | `77f7fb290be1c8b0a193dc403883bf1a6c0a0a9f916f602613047ec99e59a885` |
| 官方镜像登记表 | `platform/tools/uiflow-cloud-egress.json`，`803441ce…`，136 条哈希 |
| 默认受限站点 / UIFlow2 allowlist | 45 款中 42 款 / 39 款 |

## 限制

- 物理硬件、射频、宿主功耗与电气行为 `NOT RUN`。
- 切换后只做只读检查和候选抽样会话，未重跑 45 款全矩阵。
- 局域网网关上的浏览器 WASM guest 未实际运行，只校验资产与隔离头。
- 常驻环境的 `M5_ESP32SIM_UIFLOW_CLOUD=0` 运维开关未实测。
