# 模拟器工作台 GitHub Pages 发布与回归

- 日期为 2026-12-30，工作类型为 `report`。
- 发布及默认引擎验收为 **PASS**，旧引擎诊断为 **PARTIAL**。总体记录保留 **PARTIAL**。
- [GitHub Actions 发布任务](https://github.com/m5agent/m5stack-esp-emulator/actions/runs/52711832864) 使用[公开主线 24d6a186](https://github.com/m5agent/m5stack-esp-emulator/tree/24d6a1869dae9edda65c89b4db2e971450bace2f)，依赖 esp32sim `ae609f38`。
- 环境为 GitHub Actions 和 macOS 上的 Chrome 159.0.8154.113。执行层级为 virtual-device validation。

## 结论与依据

[线上工作台](https://m5agent.github.io/m5stack-esp-emulator/) 已加载新版本。发布包内 2,341 项资源均匹配清单。HTTPS 回读清单及 30 个资源通过，覆盖全部 8 个变更文件。默认 esp32sim 的 50 项必过用例全部通过。线上实测覆盖 AtomS3R-CAM 推理、Cardputer 全键盘以及 Core2、StickS3 和 Cardputer-ADV 的交互。

QEMU-WASM 诊断首次通过 70/72。StampPLC 启动崩溃，StickC Plus2 复位后超时。相同发布包和固件在另一浏览器补丁版本下单独复测均通过。首轮失败原因未定位。

## 文件与边界

[完整报告](report.md) · [执行记录](run.json) · [发布包](evidence/hosted-summary.json) · [HTTPS 回读](evidence/live-summary.json) · [线上交互](evidence/live-1-summary.json) · [候选包交互](evidence/local-1-summary.json) · [首轮](evidence/gate-summary.json) · [复测](evidence/replay-summary.json)

复现使用公开源码中的测试和报告中的操作步骤，无额外补丁。物理设备、云端配对与原生服务均不在本次浏览器发布验收范围内。
