# M5Stack 文档 Skill 语料更新与分发验证

## 目标与来源

从更新后的文档源重建 `m5stack-assistant-local`，继续使用现有的多语文档、SKU 查询、按 URL 读取和 Coming Soon 过滤流程。以部署后独立下载、逐文件与构建包对比为分发验收。

GitHub 补充语料的 316 篇与上次相同。原理图补充语料共 564 篇。本轮新增 Base X 和 CoreP4X 的 PDF 原理图描述，修正 StickC-Plus Watch Kit 曾引用的 Plus2 电路。三份更新共使用四份官方 PDF、十页图，均通过结构校验和重复生成回读。每份来源文件、PDF、生成 Markdown 的 SHA-256 和保留的待确认事实计数已记录。 [Base X](https://docs.m5stack.com/en/base/Base_X) [CoreP4X](https://docs.m5stack.com/en/core/CoreP4X) [StickC-Plus Watch Kit](https://docs.m5stack.com/en/accessory/StickC-Plus_Watch_Kit)

## 构建与使用验证

构建使用 `tools/knowledge/update_docs_skill.py`。主语料为 3,318 篇，另有 2,045 篇英文文档、408 篇日文文档及 701 篇 ESPHome 文档，共 6,472 篇。Coming Soon 过滤排除 36 篇，其中主语料 18 篇、英文 12 篇、日文 6 篇。中文、英文和日文产品目录各 657 条。

连续两次构建得到相同的 15,855,219 字节 ZIP，SHA-256 为 `de363ea8f7cb00600c7dbd2f0aaccd9fd1ce46df3f7614755490b55ac74335af`，包内 4,434 个文件。20 项回归测试通过。独立的 `uiflow2-coder` 候选包使用稳定版 UIFlow2 文档，继续使用已发布的 Skill 指引文件及两份独有的参考资料。归档含 402 个文件、391 篇生成文档，共 766,363 字节，SHA-256 为 `df87ed5eaa22d933e90f62ff0fa2e0b46acfdd99bba76e5ff0881b155235943a`。

## 虚拟设备验证

在断网 ARM64 Linux 虚拟机中，从只读 ext4 输入盘校验两包并运行随包脚本。虚拟机日志记录 Linux 7.0.12-linuxkit、Python 3.12.16 和退出码 0。

Assistant 包的 4,434 个文件通过 CRC 校验，6,472 篇索引正文均可读取。合并存储的 2,051 篇正文偏移正确，正文未命中 Coming Soon 标记。CoreP4X 英文页及 Tab5 英文和日文页均可按 URL 查找并读取。以 C157 和 K145 查询三种语言的商品目录，六次均命中。

UIFlow2 Coder 的 Bash 文档查找脚本返回 Chain DLight 参考页。全部 391 篇生成文档通过检查，该参考页中的 19 个示例代码块通过语法检查。

## 分发与验证边界

Skill Hub 将 Assistant 的更新计数从 5 增至 6，UIFlow2 Coder 从 17 增至 18。发布后两份归档分别独立下载。Assistant 解压得到 4,434 个文件，共 55,930,240 字节。Coder 解压得到 402 个文件，共 2,696,334 字节。所有路径和文件字节与各自构建候选一致。逐文件回读摘要见 [分发证据](evidence/skill-distribution-summary.json)。

本机既有安装版本保留。虚拟设备验证覆盖文档工具和代码语法，实机、固件行为和其他客户端安装为 NOT RUN。
