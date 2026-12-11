# RUNTIME-11 平台重排复验

平台 `e799652db3b9860417bd1fe6cc14085596b19aec` 在 `bba5fab3229269fce53ef368759bfcb3a7148b42` 上重新钉住运行时
`693a47184b964e2fcb4b941ff21cd8d47690aa1e`。重排保留已合并的 S3 BLE 功能声明。

9 个虚拟设备场景通过。Tab5 的两次 ATT `00` 相隔
60.270 来宾秒。Python 全套 2699 项，
跳过 11 项。Node 22 的 38 个合约、四个校验器、
`git diff --check` 和 PR 范围检查退出 0。

[完整平台门禁与复跑报告](report.md) · [执行摘要](evidence/summary.json)
· [结构化记录](run.json) · [原始归档](../../README.md)
