# P4 控制台对话渲染复现工程

这份工程把控制台真实使用的 `markdown.ts`、`MarkdownView.tsx`、`styles.css` 复制过来，
用一段示例对话复现「任务对话」区域的渲染结果，便于离线复核 Markdown 渲染行为。

- 复制来源：`device-test-agent` 工作区（提交后以记录中 `run.json` 的 `base_commit` 为准）
- 文件校验：
  - `markdown.ts` SHA256 `4e88460b50eaee6193dc7ad050e686dafb5ecfbdf391dbf38b87948ad5293702`
  - `MarkdownView.tsx` SHA256 `3878c3bf5080378d8c336fa109f1b869a73b9b0e0ac9f79768ebd36613ed6710`
- 依赖：React 19、react-dom 19、esbuild（本工程用控制台前端的 `node_modules`）

## 复现命令

在本目录下，用控制台前端的 `node_modules` 解析依赖：

```bash
# 1. 浏览器预览（本地静态站点）
<repo>/frontend/node_modules/.bin/esbuild preview.tsx \
  --bundle --outfile=preview.js --loader:.tsx=tsx --jsx=automatic \
  --define:process.env.NODE_ENV='"production"'
python3 -m http.server 8791 --bind <loopback>   # 打开 index.html（按脱敏规则不写出回环地址）

# 2. 静态 DOM 证据（写入记录 evidence/）
<repo>/frontend/node_modules/.bin/esbuild render-static.tsx \
  --bundle --platform=node --format=cjs --outfile=render.cjs --loader:.tsx=tsx --jsx=automatic
node render.cjs > ../../evidence/console-preview-dom.html
```

## 覆盖范围

- 覆盖：标题、无序/有序列表、表格、引用、围栏代码、行内代码、加粗、斜体、安全链接、
  行内换行、水平分割线、原始 HTML 不安全链接保持纯文本。
- 不覆盖：真实 SSE/历史事件投影逻辑（由 `buildConversation()` 决定），本工程只验证渲染层。
