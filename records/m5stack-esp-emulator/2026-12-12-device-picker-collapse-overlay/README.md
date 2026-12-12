# ESP Emulator 桌面设备选择器收起与弹窗

- 日期 `2026-12-12`
- 结果 **PASS**，范围为设备选择器和指定虚拟设备回归
- 工作类型 `code_change`
- 问题来源为 PR #478 上线后的桌面布局反馈
- 源码为 `m5agent/m5stack-esp-emulator`，基线 `2869666779256a5c47a9de4ba8f63fdd69891764`，候选 `d65d087f50881f436a5620176b959b75c07a4f1a`
- 环境为独立 Device Service、Chromium 和 esp32sim

## 结论

桌面选中设备后收起列表，顶部摘要保留设备图、名称、芯片、徽标和更换入口。手机继续用原有折叠列表。1440×900 时 CoreS3 画布增宽 447.4 px，1280×800 时增宽 429.4 px。

## 关键证据

- 桌面布局与键盘合约覆盖 1440、1280、1024 px，手机复核 390×844。
- CoreS3 Port A 超声波 Unit 挂载和 Chain Captain Auto 原生会话通过 virtual-device validation。
- 手机恢复负控拦截 native create。手机候选在原生资料请求返回 503 时使用浏览器执行，收到串口启动标记并关闭 Worker。
- [执行说明](report.md) · [结构化记录](run.json) · [尺寸](evidence/layout-summary.json) · [来宾证据](evidence/guest-summary.json)
- [复测尺寸与截图哈希](evidence/closeout-summary.json) · [1440 选择前](evidence/candidate-1440-before-pick.png) · [1280 收起](evidence/candidate-1280-selected.png) · [390 选择器](evidence/candidate-390-before-pick.png)
- [1440 基线](evidence/baseline-1440.png) · [1440 收起](evidence/candidate-1440-selected.png) · [1440 弹窗](evidence/candidate-1440-overlay.png) · [390 收起](evidence/candidate-390-selected.png)

- [PR #483 三项复核修正](followups/2026-12-12-pr483-review-fixes/README.md)

## 未覆盖项

实机、全设备运行矩阵及触及选择器的两套独立固件 runner 均为 NOT RUN。首轮宿主测试的失败和修复记录见执行说明。
