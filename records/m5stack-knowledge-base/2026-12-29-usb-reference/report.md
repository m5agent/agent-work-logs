# USB 连接器位号检索

## 缺口与修订

[首次回放](https://github.com/m5agent/agent-work-logs/blob/ca971f953168207d4638dcb1ca7dc7cd50d67519/records/m5stack-schematics-text/2026-12-29-connector-replay/report.md)的四个 USB1 查询都为空。位号匹配未覆盖带数字的 USB。增加前缀后最小夹具通过，真实图纸仍只有 19/23。进一步发现原描述以 JP2 开头，而明确标注的主体是 USB1。保留解析器的冲突拒绝规则，[另行修订描述](https://github.com/yuyun2000/m5stack-schematics-text/pull/5)以 USB1 为主语。

## 验证

先运行 pytest -q tests/test_schematic_pins.py -k numbered_usb，基线新用例报 IndexError。修订后本文件 19 项通过。完整 pytest -q 通过 8456 项，跳过 14 项。隔离 Linux 中按单图范围读取生成语料建立内存库，运行逐针查询。[输入与返回](evidence/rows.json)记录两种语料。新语料中 USB1 的 1 至 4 脚依次为 USB_5V VCC、USB1_D_N D-、USB1_D_P D+、GND。U219 的 18 项保持通过。语料版本为 3ef99703cc59ea13a0e7fb4e8927c9f71b26b882 与 f9c3d9e03a9f2510368b96e89836cac99a3ae1b9。未测设备通断、远端索引和生成式回答。

候选版本 31a2e10c94fa0fbf3b8a17696d1f0359de5a447f。回退时可恢复上述基线。未部署线上服务。
