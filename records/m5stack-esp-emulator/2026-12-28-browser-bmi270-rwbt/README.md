# ESP Emulator 浏览器版的 BMI270 测量和蓝牙启动

2026-12-28 · code_change · virtual-device validation

针对 [#496](https://github.com/m5agent/m5stack-esp-emulator/issues/496) 和 [#497](https://github.com/m5agent/m5stack-esp-emulator/issues/497)，在 macOS、Chrome 159.0.8154.113、Playwright 1.64.1 下使用 [模拟器 27b21bef](https://github.com/m5agent/m5stack-esp-emulator/commit/27b21beffa91a003b900f1945756ab876cbec2e6) 的独立静态导出，验证 Atom Lite 与 StickS3 两份原版 BIN。**这两项功能验证 PASS**。Atom Lite 启动并持续执行应用循环，StickS3 从帮助页进入振动计、转速计。两次停止后浏览器内核 Worker 与 iframe 都归零。

- [报告](report.md)和[结构化记录](run.json)列出变更、运行环境、范围与回退方式。
- [复现步骤](evidence/browser-summary.md)、[输入、输出与清理摘要](evidence/browser-summary.json)和[导出摘要](evidence/export-summary.json)给出运行时、原始输入、运行时 Flash、帧及站点摘要。
- 改动由上述源码提交提供，无额外补丁或复现工程。未验证物理传感器精度、无线电、外部蓝牙连接和配对。这两例不单独构成发布验收。

## 正式发布与 HTTPS 回验

[PR #500](https://github.com/m5agent/m5stack-esp-emulator/pull/500) 合入 [a99d0bc2](https://github.com/m5agent/m5stack-esp-emulator/commit/a99d0bc2371a51b483d5a019c5d6155773446d59)。[托管构建和部署](https://github.com/m5agent/m5stack-esp-emulator/actions/runs/52222661576)成功。[公开站点](https://m5agent.github.io/m5stack-esp-emulator/)在 Chrome 中通过两份原版 BIN、Cardputer K132 和 CoreMatrix 验证。

- **PASS**。[本机候选](evidence/browser-aggregate.json)和[托管发布版](evidence/hosted-checks-summary.json)均通过全部 50 项发布阻断检查。[部署核对](evidence/https-summary.json)覆盖清单和 22 项线上资源，其中包括全部 8 项变化。
- **PARTIAL**。兼容引擎两轮各有一次诊断未过，涉及不同设备。首次失败和单独通过的结果分别见 [PaperDIY](evidence/browser-paperdiy.json) 和 [StackChan](evidence/stackchan-summary.json)。两次失败都不能从单独复测确定根因。
- [原生 UIFlow2 回归](../2026-12-28-native-stock-runtime/README.md)独立取证。
