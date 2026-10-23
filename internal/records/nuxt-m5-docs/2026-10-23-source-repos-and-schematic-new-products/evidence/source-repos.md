# 两个源仓库的实际更新（脱敏）

## M5-Git-Doc

```text
本地 HEAD: ab7a77e   远端 HEAD: ab7a77e   （一致，shallow clone）
原脚本问题:
  - mcp 2.x 的 streamable_http_client 只 yield 2 个值，脚本按 3 个解包 -> ValueError
  - 大仓库触发 SSE 1MB 单事件上限 -> "Server-sent event exceeded the 1048576 byte limit"
修复:
  - 兼容 2/3 元组
  - max_sse_event_size=None
  - 每个仓库失败重试 3 次
执行结果: 8/8 仓库成功，共 294 页
内容差异: 与库内逐字节一致（源码目录无改动），说明 DeepWiki 快照未变化
本地提交: eb87e13（未推送）
```

## m5stack-schematics-text

```text
本地 HEAD: 7ae3eab   远端 HEAD: 7ae3eab   （一致）
问题: 仓库 zh_CN 源快照停留在 2026-09-11；git pull 不会带来新内容
处理:
  - 按 SKU 比对 nuxt-m5-docs 源，识别出 12 个新品
  - 复制 12 份产品源文档到 zh_CN
  - 重建清单两遍（第二次 UNCHANGED）
  - fetch_schematics 抓取 12 个产品的原理图（21 页）
  - 生成/校验/发布 12 份 facts 与 Markdown
清单: 537 -> 549 products
本地提交: 74d71a5（未推送，按要求）
```

## 同步回文档仓库

```text
原理图描述目录: 543 -> 555 个 md（与源仓库逐字节一致）
```
