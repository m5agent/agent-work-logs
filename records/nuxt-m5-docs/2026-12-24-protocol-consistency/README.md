# M5Stack 协议预览与 ESPHome 示例一致性核对

| 项目 | 记录 |
| --- | --- |
| 日期 | 2026-12-24 |
| 工作类型 | `report` |
| 结果 | `FAIL`，三组公开文档出现访问失败或内容不符 |
| 问题来源 | [M5Stack 文档站](https://docs.m5stack.com/)中、英、日文产品入口 |
| 源码版本 | 在线站点未披露部署提交，按浏览器采集时间与页面标记复查 |
| 环境 | macOS 26.5.1 arm64、Chrome 159.0.8154.113、Playwright 1.63.0、Pixel 7 模拟配置、HTTPS |

## 结论

**virtual-device validation** 仅覆盖 Chrome 移动设备模拟下的线上文档。Atom Printer 协议预览返回 404，完整页可读但同名功能的指令不同。日文 Stamp Timer Power2 协议的 SKU 和五个信号字段异常。Chain DualKey 英文、日文的两份 ESPHome 示例对同一左侧 UART 给出相反配置。

## 关键证据

- **运行**　[复现脚本](code/protocol.py)在三种语言分别从三个产品进入协议或示例，合计九条路径。
- **构建和部署**　不适用。读取线上页面，未构建或更新站点。
- **服务执行**　九个入口返回 200，Atom Printer 三语协议预览首次与重试均为 404，点击完整页都返回 200。
- **观测记录**　[浏览器摘要](evidence/browser-summary.json)保留访问时间、源路径、错误提示、表格标记和示例中的字段。

## 文件与未覆盖项

[报告](report.md)说明复现方法、差异和建议。[结构化记录](run.json)含检查结果和摘要。[依赖清单](code/requirements.txt)用于重放。未修改上游，无补丁。未运行固件或核实实际接线，不能用这些差异选定指令参数或判断引脚方向。
