# 火山知识库 Basic 传感器检索诊断

- 日期：`2026-10-27`
- 结果：`PARTIAL`（检索链路可达、回答漂移已复现；生产知识未修改）
- 工作类型：`service_debug`
- 问题来源：用户反馈线上 chatbot 在询问 M5Stack Basic 的传感器时没有返回稳定结果
- 源码版本：`nuxt-m5-docs @ 61e825a2a8894020232ff613a4ebadfc10592cce`
- 环境：macOS 工作站；公开 M5Stack 文档仓库、M5Stack 官方 MCP 检索与线上 chatbot 接口

## 结论

火山知识库和线上检索链路均可用。只读文档列表返回 4355 个文档，其中 15 个名称含 `Basic`，并明确包含 Basic、Basic v2.6、Basic v2.7 三份核心 CSV；Basic 产品页也确实能被线上检索召回。问题主要出在资料口径和回答器的查询扩展：同一线上接口对相近问题分别回答“Basic 没有板载传感器”“可外接哪些传感器”和“Basic v2.6/v2.7 板载 MPU6886/SH200Q”，三者互相矛盾。用同一问题稍后重跑又返回了正确结论，说明回答链存在非确定性漂移。

SKU 级产品选型与 I2C 映射均显示 `K001`、`K001-V26`、`K001-V27` 没有 IMU；`K002 Gray` 才有 `MPU6886+BMM150`。知识库中的 GitHub DeepWiki 摘要把 `Basic/Gray/GO/Fire` 合并成同一 board family 后笼统写成 `MPU6886/SH200Q`，回答器又会在检索前自行把 Basic 扩展为 `MPU6886`，因此产生跨型号串用。

本次已向 M5Stack 知识反馈通道提交可复现问题，反馈被接收并进入人工评估；并在 `shaoxiang/nuxt-m5-docs` 创建文档 issue [#1](http://gitlab.m5stack.com/shaoxiang/nuxt-m5-docs/-/issues/1) 交由文档组确认和修复。没有修改生产文档、CSV、注册表或火山知识库内容。

## 关键证据

- `evidence/query-summary.md`：三组线上查询、检索改写和最终回答差异
- `evidence/query-followup-20261027.md`：同一问题稍后重跑时恢复正确的复测
- `evidence/volcengine-document-list-summary.txt`：火山知识库只读文档列表统计
- `evidence/gitlab-issue-1.md`：提交给文档组的 issue 状态
- `evidence/source-hashes.txt`：相关文档哈希与 SKU 级规格摘录
- `code/reproduce-basic-sensor.mjs`：只依赖 Node.js 18+ 的复现脚本
- `report.md`：完整根因、验证边界和建议

## 文件

- `report.md`：完整报告
- `run.json`：结构化记录
- `evidence/`：脱敏后的查询摘要和源码证据
- `code/`：可重建复现脚本
- `patches/`：不适用，本次未修改生产数据

## 未覆盖项

- 未修改 `nuxt-m5-docs` 产品页、知识库 CSV 或 DeepWiki 来源文档。
- 未重跑火山增量同步，因此修正后的召回效果尚未验证。
- 未进行实机 I2C 扫描；本记录只处理知识内容和问答链路，不据此新增硬件测量结论。
- 用户最初看到的“没找到”原文没有保留，本次复现到的是同一主题下的检索改写、无板结论文本和错误型号回答。
