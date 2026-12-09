# Tab5 DSI RX 平台交付校验

平台 head `1430acafa5f24ca3b46c70ec40b4f1a3a3bdf9a7` 固定 [esp32sim PR #48](https://github.com/m5agent/esp32sim/pull/48)
验证的运行时。完整平台 unittest 执行 2659 项，
结果 `PASS`。静态检查覆盖运行时覆盖率、外设目录、历史
QEMU 配置合同、生成快照和 PR 范围。旧配置合同检查只读取配置。

[检查命令和结果](checks-summary.json) · [原版会话证据](../../README.md)。

P4 hello 三组交替运行的指令数与串口字节相同。基线和候选的
宿主用户 CPU 时间中位数分别为 1.92 秒、1.93 秒。
[计时命令和摘要](p4-hello-timing-summary.json)。
