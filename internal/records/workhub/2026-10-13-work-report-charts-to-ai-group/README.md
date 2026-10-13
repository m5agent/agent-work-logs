# 2026-10-12 工作与项目汇报（图表版）发布至企业微信「M5 AI推进小组」

- 日期：`2026-10-13`
- 结果：`PASS`（两张图表由 diagram-design 技能生成并导出 PNG；企业微信 3 条消息发送成功）
- 工作类型：`report`
- 问题来源：用户要求把前一日（2026-10-12）统计做成图文版推到「M5 AI推进小组」
- 数据版本：同批统计记录 `internal/records/workhub/2026-10-13-yesterday-work-and-project-statistics/`
- 环境：Apple Silicon 工作站；`diagram-design` 技能（system 字体模式）；默认 `python3` + Playwright（Chromium 1243）；`wecom-cli 1.3.0`

## 结论

用 `diagram-design` 技能生成两张图表并导出 PNG，连同 Markdown 汇总共 3 条消息推送到企业微信内部群：
**项目维度 Top 8（横向柱状图）**、**工作内容主题分布（柱状图）**。三条消息均返回 `success=true`。

**过程纠正**：首版由本地 Pillow 手绘汇报卡片，用户指出「应该用新装的图表技能、图太丑」，遂废弃该版本，
改用图表技能按其柱状图规范重做（含字体策略、坐标轴与网格线规则、单一焦点色规则）。

## 关键证据

- 图表来源：`diagram-design` 技能 `references/type-bar.md` 规范；viewBox `1000×500`，PNG 导出 `2000×1000`（scale 2）。
- 焦点规则：每图最多 1 个 accent 条（项目图=当日最高项目；主题图=并列最高之一，并在图例标注并列关系）。
- 字体：按 style-guide 的 `system` 字体源模式，省略 Google Fonts 请求，使用系统 + 中文回退字面栈；导出无字体告警。
- 导出：使用技能 `references/export.md` 规定的 Playwright 截图脚本，`omit_background=True`，仅截取 SVG（图表本体）。
- 发送：Markdown 1378 字节；两张图经 `media upload --type image` 上传后发送；三条消息皆 `success=true`。
- 产物指纹：HTML/PNG 各两个，SHA256 见 `evidence/delivery-summary.txt`。

## 文件

- `report.md`：完整报告（做法、验证、边界、风险）
- `run.json`：机器可读记录
- `evidence/delivery-summary.txt`：产物指纹与发送结果摘要（脱敏）

## 未覆盖项

- **出站送达无独立回执**：企业微信会话列表的 `last_msg_time` 只反映入站消息，CLI 侧无法自证群内已显示，需以群内实际显示为准。
- **未做品牌化换肤**：技能样式仍为出厂默认皮肤（已在交付说明中明示），未按 M5Stack 品牌定制 token。
- **图表口径依赖上游统计**：数字来自同批统计记录，未在本记录内重新取数。
- **未验证其它客户端渲染**：PNG 尺寸与可读性只在本机核验，未在移动端企业微信中检查。
