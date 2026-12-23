# m5stack/M5Module-2Relay-13.2#1 README documentation link fix 报告

## 背景

- 来源：https://github.com/m5stack/M5Module-2Relay-13.2/pull/1（作者 bobr-tools）
- 现象或需求：README 的 MODULE 2RELAY 文档链接因文档站路径调整返回 404，作者提议更新链接。
- 目标：验证旧链接失效、新链接指向同一模块页面，并确认改动范围。

## 结论

- 状态：PASS（code-level verification）
- 关键判断：旧 URL 确实 404；新 URL 200 且页面标识为 `Module13.2 2Relay`；PR 仅替换 README 一行链接。
- 改动范围：`README.md` 单行链接；无代码、无构建配置变更。

## 证据

### 代码或配置

```diff
-- [Document & Datasheet - MODULE 2RELAY](https://docs.m5stack.com/en/module/2Relay%2013.2%20Module)
+- [Document & Datasheet - MODULE 2RELAY](https://docs.m5stack.com/en/module/Module13.2_2Relay)
```

### 执行

- 环境：macOS；`gh` CLI；`curl -L --max-time 30`；日期 2026-12-23T10:17:57Z
- 命令：`gh pr view 1 --repo m5stack/M5Module-2Relay-13.2 --json ...`、`gh pr diff 1`、`curl` 状态码检查
- 结果：
  - `https://docs.m5stack.com/en/module/2Relay%2013.2%20Module` → HTTP 404
  - `https://docs.m5stack.com/en/module/Module13.2_2Relay` → HTTP 200，页面包含 `Module13.2 2Relay`
  - `https://github.com/m5stack/M5Module-AC-2Relay/blob/main/docs/2RELAY.pdf` → HTTP 200

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | 不适用 | 仅文档修改 |
| transport | PASS | 两个 URL 的 HTTP 状态码与最终 URL |
| device_response | NOT RUN | 文档链接改动，无运行时行为 |
| data_behavior | PASS | 新页面标题/正文标识为 Module13.2 2Relay |
| visual_or_physical | NOT RUN | 未做浏览器渲染或硬件验证 |

## 验证边界

未验证 datasheet PDF 与文档正文内容准确性，未检查文档站其他语言页面。本 PR 不涉及固件或外设，无硬件/虚拟设备验证需求。

## 风险与回滚

仅 README 链接文本变化，风险极低；回滚即还原该行链接。
