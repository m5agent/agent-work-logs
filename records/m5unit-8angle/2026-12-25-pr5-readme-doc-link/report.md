# m5stack/M5Unit-8Angle#5 README documentation link fix 报告

## 背景

- 来源：https://github.com/m5stack/M5Unit-8Angle/pull/5（作者 bobr-tools）
- 现象或需求：README 的 Unit-8Angle 文档链接返回 404，作者提议更新为当前文档站地址。
- 目标：验证旧链接失效、新链接指向同一产品页面，并确认改动范围。

## 结论

- 状态：PASS（code-level verification）
- 关键判断：旧 URL 确实 404；新 URL 200 且页面标题为 `Unit 8Angle`、SKU 为 `U154`；PR 仅替换 README 一行链接。
- 改动范围：`README.md` 单行链接；无代码、无构建配置变更。

## 证据

### 代码或配置

```diff
-- [Document & Datasheet - M5Unit-8Angle](https://docs.m5stack.com/en/unit/UNIT%208Angle)
+- [Document & Datasheet - M5Unit-8Angle](https://docs.m5stack.com/en/unit/Unit_8Angle)
```

### 执行

- 环境：macOS；`gh` CLI；`curl -L --max-time 20`；日期 2026-12-25T10:16:27Z
- 命令：`gh pr view 5 --repo m5stack/M5Unit-8Angle --json ...`、`gh pr diff 5`、`curl` 状态码与页面标记检查
- 结果：
  - `https://docs.m5stack.com/en/unit/UNIT%208Angle` → HTTP 404
  - `https://docs.m5stack.com/en/unit/Unit_8Angle` → HTTP 200，页面含 `Unit 8Angle` 与 `SKU:U154`
  - `https://github.com/m5stack/M5Unit-8Angle/blob/main/docs/8Angle_I2C_Protocol.pdf` → HTTP 200

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | 不适用 | 仅文档修改 |
| transport | PASS | 两个 URL 的 HTTP 状态码与最终 URL |
| device_response | NOT RUN | 文档链接改动，无运行时行为 |
| data_behavior | PASS | 新页面标题与 SKU 标识为 Unit 8Angle / U154 |
| visual_or_physical | NOT RUN | 未做浏览器渲染或硬件验证 |

## 验证边界

未验证 datasheet PDF 与文档正文内容准确性，未检查文档站其他语言页面。本 PR 不涉及固件或外设，无硬件/虚拟设备验证需求。

## 风险与回滚

仅 README 链接文本变化，风险极低；回滚即还原该行链接。
