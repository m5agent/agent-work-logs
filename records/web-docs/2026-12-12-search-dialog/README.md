# 文档站搜索框的 Esc 与同页定位

- 日期为 2026-12-12。
- 结果为 **PASS**（virtual-device validation），工作类型为 `report`。
- 问题来自文档搜索弹窗的键盘回归。独立示例以本次记录的 [源码](code/search-dialog.cjs) 为准，文件摘要见 [run.json](run.json)。
- 运行环境为 Node.js 26.14.0、Playwright 1.62.1 和 Chrome 158.0.8127.108。

## 结论

在有查询文字的原生搜索框中，按一次 Esc 清空了输入，弹窗仍在。显式处理后，同一按键关闭弹窗并恢复焦点。选取当前页面的结果时也能关闭弹窗并定位到目标标题。

## 关键证据

- 运行 `node code/search-dialog.cjs`，比较原生行为与显式关闭两组结果。
- [浏览器事件结果](evidence/chrome.json) 记录输入框、焦点、弹窗及章节定位。
- 测试使用内存中的 HTML，无部署、固件、实机或补丁。
- [完整报告](report.md) 包含操作步骤、限制及回退方式。

## 未覆盖项

其他浏览器的原生 Esc 默认行为、真实输入法组合输入和实体触屏设备均为 NOT RUN。
