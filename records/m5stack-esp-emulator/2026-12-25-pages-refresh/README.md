# 模拟器 Pages 更新和浏览器回归

2026-12-25 · code_change · PARTIAL（站点更新成功，旧引擎的一次启动崩溃原因待查）

[公开工作台](https://m5agent.github.io/m5stack-esp-emulator/) 的上次部署停在 12 月 7 日。本次发布采用 [m5stack-esp-emulator 的 b5d79c7f](https://github.com/m5agent/m5stack-esp-emulator/commit/b5d79c7f698916704e31e2d4d6735fec9430ec20)，在 macOS 的 Chrome 159.0.8154.113 执行浏览器 WASM 虚拟设备验证（virtual-device validation）。

## 结果与依据

- GitHub 的 macOS 资源不足，三次标准构建均未能收齐两个目标。按仓库的预构建流程在本地完成验收并通过 [GitHub Pages 部署](https://github.com/m5agent/m5stack-esp-emulator/actions/runs/51781787328)。
- [发布包](https://github.com/m5agent/m5stack-esp-emulator/releases/tag/pages-20261225-b5d79c7f)包含 2,341 个清单文件。HTTPS 回读的清单和全部 69 个新增或更新的文件与包内一致。
- 本机的 50 项必过用例全部通过。72 项独立诊断有 71 项首次通过。PaperS3 在 QEMU-WASM 启动时异常，单独复测成功。
- 从公开页面切换至 CoreS3，运行示例并触摸屏幕，画面显示输入坐标，停止后 Worker 数量归零。

## 文件和边界

参阅[完整报告](report.md)、[执行记录](run.json)、[聚合结果](evidence/aggregate-summary.json)及[线上回读](evidence/https-touch-summary.json)。修复和复现脚本均在上述源代码提交中，无另附补丁或工程。未取得托管 macOS 全流程通过的结果。没有验证实机或本机原生服务。
