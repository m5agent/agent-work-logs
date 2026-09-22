# M5Agent 自主开发测试宣传视频（小红书竖版）

- 日期：`2026-09-22`
- 结果：`PASS`（成片已渲染并 ffprobe 校验；选题素材来自已归档的实机验证记录）
- 工作类型：`report`
- 问题来源：同事在内部沟通群提出的宣传需求（“做一个视频发给我，我要发小红书”）
- 源码版本：不适用（本机 Remotion 工程 `~/Documents/remotion-social-video`，Remotion `4.0.527`）
- 环境：Apple Silicon macOS、Node 22.14、ffmpeg 9.0.2、本机 Chrome、macOS `say` 中文语音

## 结论

用 Remotion 生成了一条 **1080x1920 / 30fps / 53.4 秒 / H.264 + AAC** 的小红书竖版成片，
讲述 M5Agent“一句话需求 → 构建 → 实机验证 → 还原归档”的全流程。成片已 ffprobe 校验，
视频流、音频流、帧数与时长全部符合；画面逐幕抽帧复核通过。

叙事素材取自本仓库已归档的实机记录
`internal/records/m5gfx/2026-09-22-idf-stable-sticks3-compat/`：构建矩阵 4 组全部 `succeeded`、
实体 StickS3 自动识别板型、看门狗告警的自我隔离、测试后设备原样刷回。

**交付物**：`video/m5agent-autotest.mp4`（6.5 MB）。

## 关键证据

- 构建或运行：`npx remotion render M5AgentAutoTest …`（1600 帧全部 Rendered / Encoded）
- 产物或部署：`video/m5agent-autotest.mp4`，6,539,785 B
- 实机或服务执行：不适用（本轮为内容生产，不含新的硬件操作）
- 日志、测量或协议：`evidence/render-verification.md`（ffprobe 字段）、
  `evidence/narration-timeline.json`（配音逐句起始时间）、`evidence/stills/`（7 帧抽帧）

## 文件

- `report.md`：完整报告（选题、脚本、制作管线、验证与边界）
- `run.json`：结构化记录
- `evidence/`：渲染校验、配音时间轴、抽帧、封面候选（`cover.png`）
- `video/`：成片
- `code/`：可重建的 Remotion composition 与音频脚本
- `patches/`：不适用

## 未覆盖项

- 未验证视频在企业微信桥接中的实际送达（桥接的“视频处理”能力此前标注为未验证），本轮只产出文件；
- 未做配音音质的听感评审：语音为 macOS `say` 合成，未由人工逐句校对；
- 成片中的治具相机画面沿用内部记录证据，未做二次实拍；
- 未做小红书平台侧的审核口径预检（仅按脱敏规则自检）。
