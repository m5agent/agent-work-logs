# 正式 Pages CoreS3 麦克风、SD 和 Speaker 音频复验

浏览器 WASM 虚拟设备验证。生产工作流 `46360148857` 部署了 `ed2db6c9f12716bc15d3f9f57e869f671588e480`。清单 SHA-256 为 `1ebb8ce6fe5bef5372fd3ec9f06f94b9fd581291150e54fcf0d8e1aa594f1543`。esp32sim fork `4cbb3e94091442386cea09aa2f1287725c1b995e`，WASM SHA-256 `d0e7b461c929e0b8cbbef9e16d882672371aa3695aa6ff7c6d533ea6a4883b42`。

| 路径 | 同次来宾和浏览器结果 |
| --- | --- |
| UIFlow2 Mic | 同一来宾两次连续运行和中断均通过。每次实际屏幕依次显示 `rec...`、`play...`、`done`，I²S 和 WebAudio 每次均交付 119,958 个非零采样，频率为 733.33 Hz。 |
| Arduino WAV | 公开 gzip 解压后的 SD 摘要与原始 64 MiB 种子 `93a9550a6d325ec8be0d9710eb7c079af24ba7d5ffb8c5c2db423c26e6fb1233` 完全一致。Worker 的 SD 装配进入控制器。实际来宾读到 384,044 字节 WAV，并输出 `Segmented playback completed!`。I²S 和 WebAudio 均取得 575,037 个非零采样和全部 12 段交替音调。 |
| Speaker 素材与自动播放 | 固定官方 URL 返回 HTTP 200。目标 `/flash/res/audio/poweron_2_5s.wav` 的来宾摘要为 `07f0d5ad0bac7bdca38388c52e6daf9042811c7a5cd5c36f1c383be4b236f14c`，未见 ENOENT。完整 120,586 个非静态播放段采样按原例程的分块重采样对照，相关系数为 0.99999936。自动播放的来宾和 WebAudio 字节相同。 |
| Speaker 原画面点击 | 实际触摸 (160,120) 后来宾 I²S 仍取得完整素材的匹配片段（相关系数 0.99999936）。WebAudio 比同一捕获少 960 个样本，最佳对应片段相关系数 0.99805764，本次点击的全波形门禁失败。 |

UIFlow2 组合固件为 `b9fe8334023c1b1f95e7c51b3a63724e621a6789812083848ed3ea7eaa332d49`，Arduino WAV 固件为 `22eb0ffce846a6175de97e2c2f82c02bbef092724874b317297cf5c95751bff5`，官方 Mic 和 Speaker 源码摘要见收据。每个会话停止后关闭 AudioContext 并回收 Worker。Speaker 保留待含 [PR #306](https://github.com/m5agent/m5stack-esp-emulator/pull/306) 的后续线上复验。此产物不随站点分发原 WAV。实体设备未执行。

用正式 Pages 选择 CoreS3，将 Mic 确定性 WAV 送入虚拟 I²S RX，跑原脚本两轮。用原合并 Arduino 固件启动，核对浏览器装配器提供的原 SD 种子。运行原 Speaker 脚本，用实际 LCD Play 触摸触发，再将 Worker 输出和已送入 WebAudio 的 PCM 分别与官方源 WAV 分块重采样对照。收据保留摘要与计数，原波形和临时端点未附带。

[运行摘要](run.summary.json) · [生产工作流](https://github.com/m5agent/m5stack-esp-emulator/actions/runs/46360148857) · [官方素材 PR #299](https://github.com/m5agent/m5stack-esp-emulator/pull/299) · [原 SD 种子 PR #300](https://github.com/m5agent/m5stack-esp-emulator/pull/300)
