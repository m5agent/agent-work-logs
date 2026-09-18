import { Markdown } from "./MarkdownView";

export const agentReply = `## 结论

已把 M5Unified 升级到 \`0.2.6\`，编译与硬件验收都通过。

- 构建：**esp32s3 / IDF v5.5.5** 成功，日志 SHA-256 \`9f2c1a...\`
- 设备：串口断言 \`BOOT OK\` 命中，\`uart_trusted=true\`
- 未验证：低功耗电流（设备未接测量模块）

### 变更文件

| 文件 | 变更 | 结果 |
| --- | --- | --- |
| \`platformio.ini\` | 固定依赖版本 | PASS |
| \`src/main.cpp\` | 使用新 API | PASS |

\`\`\`cpp
// 关键改动
M5.begin();
M5.Display.println("Ready");
\`\`\`

> 注意：未做电流测量，所以功耗结论为 PARTIAL。

参考 [M5Unified 仓库](https://github.com/m5stack/M5Unified)。

**下一步**：接入测量模块后补测待机功耗。`;

export const samples = [
  {
    role: "user",
    meta: "工程师 · 09/18 14:02",
    text: "把 https://github.com/m5stack/M5Unified 升级到最新版本，目标 esp32s3，编译并做一次上电冒烟测试。",
  },
  { role: "codex", meta: "Codex · 09/18 14:19", text: agentReply },
  {
    role: "system",
    meta: "系统 · 09/18 14:20",
    text: "当前模型不支持结构化输出，已自动去掉 output schema 重试。",
  },
  {
    role: "codex",
    meta: "Codex · 09/18 14:21",
    text: "行内示例：`idf.py build`、**加粗**、*斜体*、以及不安全链接 [点我](javascript:alert(1)) 保持纯文本。\n\n1. 第一步\n2. 第二步，换行继续\n\n---\n\n结束。",
  },
];

export function Conversation() {
  return (
    <section className="task-detail">
      <section className="detail-section conversation-section">
        <h3>对话</h3>
        <div className="conversation">
          {samples.map((sample, index) => (
            <article className={`turn ${sample.role}`} key={index}>
              <span className="turn-meta">{sample.meta}</span>
              <div className="turn-body"><Markdown text={sample.text} /></div>
            </article>
          ))}
        </div>
      </section>
    </section>
  );
}
