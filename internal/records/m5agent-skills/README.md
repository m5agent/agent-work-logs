# m5agent-skills 记录

`m5agent` 本机全局技能（`~/.codex/skills`）相关的内部记录：技能获取与安装、技能内容审计、
技能自带客户端/工具链的连通与行为验证。

| 日期 | 主题 | 结果 | 记录 |
| --- | --- | --- | --- |
| 2026-10-20 | 配置内网文生图 Skill（LAN OpenAI Images 端点） | PASS（主/备模型均实测；密钥仅本机 600 配置） | [查看](2026-10-20-lan-image-gen-skill/) |
| 2026-10-20 | 安装 ov-experience-memory 经验 Skill（Codex 全局） | PASS（API 直取安装；npx 克隆卡住已绕行） | [查看](2026-10-20-ov-experience-memory-skill-install/) |
| 2026-09-21 | UIFlow2 coding skill 与官方文档审计（StickS3 真机链路） | PARTIAL（静态与工具链验证 PASS；真机 REPL 结构性不可用） | [查看](2026-09-21-uiflow2-coder-skill-audit/) |
| 2026-10-12 | WorkHub 项目数据 skill 安装与端到端连通测试 | PASS（安装 + 四层客户端测试；原生 MCP 与自动加载 NOT RUN） | [查看](2026-10-12-workhub-project-agent-skill-install-and-test/) |
| 2026-10-13 | workhub-project-agent（日报系统 skill）内容更新与重新发布 | PASS（更新/验证/发布/回读通过；重启加载与其他环境 NOT RUN） | [查看](2026-10-13-workhub-project-agent-skill-update/) |
| 2026-10-13 | workhub-project-agent：拉取 Hub 上游更新并验证游标分页 | PASS（安装一致 + 6 页取满 117 条；重启加载与分页边界 NOT RUN） | [查看](2026-10-13-workhub-project-agent-hub-update-pull/) |
| 2026-10-13 | workhub-project-agent 使用复盘与优化建议（交技能优化人员） | PASS（P0 静默错解/文档缺失/能力缺口分级 + 8 条复现） | [查看](2026-10-13-workhub-project-agent-usage-feedback/) |
| 2026-10-14 | workhub-project-agent：拉取 Hub 大版本（新增 analysis 操作）并验证 | PASS（安装一致 + analysis 端到端 + 反馈项回归；重启加载与管理层成稿 NOT RUN） | [查看](2026-10-14-workhub-project-agent-hub-update-analysis-op/) |
| 2026-10-15 | workhub-project-agent：拉取 Hub 更新（task_category / read 分页）并验证 | PASS（新能力验证通过；blocker 判定精度仍未修） | [查看](2026-10-15-workhub-project-agent-hub-update-task-category/) |
