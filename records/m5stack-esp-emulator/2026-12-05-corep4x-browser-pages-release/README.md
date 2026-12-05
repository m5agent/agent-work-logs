# M5Stack ESP 模拟器 Pages 发布（Core P4X 浏览器多点触控）

- 日期：`2026-12-05`
- 结果：`PASS`
- 工作类型：`report`
- 问题来源：正式站点发布，无对应 Issue
- 源码版本：`github.com/m5agent/m5stack-esp-emulator @ 59ffcde98d428c0fa2ed1d2a9b17aa04769b1f6e`
- 环境：macOS arm64 本机 Chrome 156（Playwright Chromium，headless，SwiftShader ANGLE）访问正式 HTTPS 站点；发布与全量门禁在 GitHub 托管 macOS 15 runner 上执行

## 结论

标准生产工作流从 `main` `59ffcde9` 完成构建、122 例浏览器门禁和 Pages 部署；必需门禁 50/50
通过，冻结 QEMU-WASM 诊断 65 通过、7 失败（均为子进程非零退出，未进入断言）。
2,281 个线上资产（326,846,239 字节）与 Actions 导出逐项长度和 SHA-256 一致。
正式 HTTPS 地址上的 Core P4X 显示、三点触控和 UserDemo 滑动，以及 CoreS3 冻结 QEMU-WASM
存量参考共 49 项检查通过，Stop 后 Worker 与 iframe 均归零。
发布标签 `pages-20261205-59ffcde9` 指向已部署提交。

结论层级为 `delivery`（部署与发布）与 `visual_or_physical`（浏览器虚拟设备画面与输入）。
物理硬件、native Device Service 路径和全部设备的线上复验不在本记录范围。

## 关键证据

- 构建与门禁：[run 47436091692](https://github.com/m5agent/m5stack-esp-emulator/actions/runs/47436091692)，
  `build_runtimes` 两个内核、`build`、`deploy` 均 success。
- 产物与部署：manifest `38dc897b…450f92`，2,281 资产 / 326,846,239 字节，
  esp32sim WASM `8db166c9…f9630644`。
- 线上回读：全部 2,281 个资产长度与 SHA-256 匹配导出，0 失败；
  见 `evidence/site-comparison-summary.json`。
- 虚拟设备执行：Core P4X display / multi-touch / user-demo、CoreS3 QEMU 存量参考；
  见 `evidence/live-guest-summary.json` 与 4 张原始帧 PNG。
- 发布身份：`evidence/release-identity.json`。

## 文件

- `report.md`：完整报告
- `run.json`：结构化记录
- `evidence/`：门禁摘要、线上比对摘要、来宾摘要、原始帧与发布身份

## 未覆盖项

- 物理硬件、实体面板时序、RF、功耗和机械行为：`NOT RUN`。
- native Device Service 路径：`NOT RUN`，本记录只覆盖静态 Pages。
- 线上浏览器复验只覆盖 Core P4X 与 CoreS3 两条路径，不是全部 36 个准入板型。
- 本机线上复验使用 SwiftShader 软件渲染，不构成硬件 ANGLE 渲染结论。
- 冻结 QEMU-WASM 诊断的 7 个失败未在本记录中重新定位。
