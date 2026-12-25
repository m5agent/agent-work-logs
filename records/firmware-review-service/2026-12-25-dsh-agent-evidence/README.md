# 虚拟设备截图和串口记录的联合复核

2026-12-25 · code_change · PASS · virtual-device validation

固件审查中的快捷键说明会触发本地文字匹配，单帧分类也无法识别画面与串口记录的冲突。使用 firmware-review-service `c15137cc163c91a6de35aeccd144ba501df822ba`，在 macOS arm64、esp32sim、DSH 0.3.0-rc.2 和 deepseek-flash 上验证。

两个原始 BIN 都完成虚拟启动、输入、运行观察、停止、归档和读图。保留同一张帮助页，分别换入两组模拟异常信号，Agent 两次都指出冲突。提交前的离线检查拒绝了被修改的回执。

- [方法、结果与限制](report.md) · [结构化记录](run.json)
- [设备执行摘要](evidence/virtual-summary.json) · [图像与串口对照](evidence/control-summary.json)

源码用提交号追溯。未附程序、补丁、截图和串口原文。没有执行实物测试或固件发布，未估计总体准确率。单独的图像对照有一次无效响应，OCR 回退仍可能误报。
