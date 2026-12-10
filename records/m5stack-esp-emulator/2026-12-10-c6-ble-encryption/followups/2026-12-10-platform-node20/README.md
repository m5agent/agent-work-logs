# Node 20 平台全量复跑

2026-12-10，平台 `b3bd5125f83e8564573392d1292cf4434dd45a80`，
Node.js `20.20.2`、Python `3.13.15`。原 Node 26 运行的四处启动参数
错误保留在[原报告](../../report.md)。

```sh
PYTHONPATH=platform/tools python3 -m unittest discover -s platform/tests -p 'test_*.py'
```

完整复跑 `PASS`，2664 项中 2653 项通过，11 项按仓库条件跳过。
四个生成验证器、Node 合同、PR 范围、复现脚本和三类 Device Service 用例复验
的结果见[原报告](../../report.md)。

平台 PR #448 的 GitHub Actions 在同一提交上也通过了 `platform-contracts` 和
`network-namespace-policy`。[CI 记录](https://github.com/m5agent/m5stack-esp-emulator/actions/runs/48471547162)
