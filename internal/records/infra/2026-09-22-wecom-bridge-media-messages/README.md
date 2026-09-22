# 基础设施 企业微信桥接支持图片/文件消息

- 日期：`2026-09-22`
- 结果：`PASS`（媒体发送链路实测通过：上传返回 media_id，发送返回 errcode 0）
- 工作类型：`infra_baseline`
- 问题来源：用户在群里询问能否发图片，桥接当时只能回文本
- 环境：macOS 工作站、企业微信长连接桥接服务

## 结论

桥接此前只投递文本。现已支持图片与文件，并已实测发出。

机制：Agent 在最终回复里用标记声明要携带的本地文件，桥接抽取标记后上传并作为**独立媒体消息**发送，
标记本身不显示给用户。

实测：`uploadMedia` 返回 media_id，`sendMediaMessage` 返回 `errcode 0 / errmsg ok`。

## 关键证据

- 实现与验证：`report.md`
- 实测输出：`evidence/media-send.md`
