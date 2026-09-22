# Remotion 视频工具链就绪报告

## 一、能力定位（Remotion 与 ffmpeg 分工）

| 工具 | 擅长 | 不擅长 |
| --- | --- | --- |
| Remotion | 用 React/HTML/CSS **生成**视频：文字动画、转场、动效、数据驱动序列、字幕、模板化；每一帧可控 | 处理现成素材 |
| ffmpeg | **处理**已有素材：裁剪拼接、转码压缩、抽帧、GIF、音轨替换 | 做设计感动效 |

两者互补：Remotion 出成品，ffmpeg 做最终编码、音轨、以及处理用户提供的视频素材。

## 二、环境与工程

- 插件：`remotion@openai-api-curated`，配置中 `enabled = true`，提供 12 个 skill；
- 工程：`~/Documents/remotion-social-video`（脚手架 + 依赖安装完成），Remotion `4.0.527`；
- 前置：Node 22.14、npm 10.9.2、ffmpeg 9.0.2、本机 Chrome。

## 三、发现并修复的阻塞问题

### 现象

首次执行渲染命令时，Remotion 尝试下载 **Chrome Headless Shell**：

- 进程挂起 **10 分钟以上**；
- 与 Google 的连接保持 ESTABLISHED，但**缓存目录始终没有落盘**；
- 无任何进度输出。

### 处理

终止该进程，改为**使用本机已安装的 Chrome**：

```ts
Config.setBrowserExecutable(
  "/Applications/Google Chrome.app/Contents/MacOS/Google Chrome",
);
```

### 效果

| 阶段 | 修复前 | 修复后 |
| --- | --- | --- |
| 打包 | 卡在下浏览器 | 413ms |
| 静帧渲染 | 无法进行 | 成功，20KB |
| 视频渲染（60 帧） | 无法进行 | 成功 |

## 四、验证

| 步骤 | 结果 |
| --- | --- |
| 列出 composition | 成功（`MyComp`，30 帧 / 1280x720 / 60fps） |
| 渲染静帧 | 成功，产物 20KB |
| 渲染视频 | 成功，60 帧全部渲染并编码 |
| ffprobe 校验产物 | H.264 / 1280x720 / 30fps / 60 帧 / 2.0 秒 |

渲染出的画面是**空白**——因为脚手架给的是空白模板、尚无内容，属预期；本步骤验证的是管线可用性。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | PASS | 脚手架与依赖安装成功，打包 413ms |
| transport | NOT RUN | 不涉及 |
| device_response | PASS | 静帧与视频均真实产出 |
| data_behavior | PASS | ffprobe 校验编码、分辨率、帧率、帧数、时长全部符合 |
| delivery | PASS | 产物已清理，工程保持干净 |

## 验证边界

- 只渲染了**空白模板**，未验证真实图片序列、文字动画、音频混流、字幕等实际内容；
- 未验证长视频（分钟级）的渲染耗时与稳定性；
- 未验证 Remotion Studio 预览（预览需长驻进程，本轮未启动）。

## 风险与回滚

- 渲染依赖本机 Chrome；若 Chrome 被卸载或升级路径变化，需更新配置；
- 工程独立于工作记录仓库，可整体删除，不影响其他服务。
