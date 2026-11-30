# 正式 CoreS3 工作台完整音频复验

浏览器 WASM 虚拟设备验证。[生产 Pages 运行 46380197588](https://github.com/m5agent/m5stack-esp-emulator/actions/runs/46380197588) 对应 [发布版本](https://github.com/m5agent/m5stack-esp-emulator/releases/tag/pages-20261130-12ace971)。HTTPS 回读清单 SHA-256 `d17137ae744585c054668f498b4d0267f8f9ee64f90c7238ed6e9850fc43b62f`，工作台提交 `12ace97176f1fd3138a7dbcfa675f41d811ab4ca`，fork `95c38ee42a52d3523b1e11aae1b9506383a16d39`，esp32sim WASM `6231182b233dc5a560af56b5fe0364b5980ab0a1bb532d4e8a8cd2670ca16e3c`。两份 UIFlow2 Python 使用固定 CoreS3 v2.5.3 工作台固件 `b9fe8334023c1b1f95e7c51b3a63724e621a6789812083848ed3ea7eaa332d49`。

## Speaker #271 与 #248

原 Python SHA-256 为 `ec7f07036410d52e87ad801dc36b861802d28daa2d05bb320326a399fc1f7273`。点击 Run 后，浏览器从固定官方 `m5stack/uiflow-micropython@a61a29409f09f1f4bebae05e15c4bd6dcc4956b6:examples/hardware/speaker` 直取原 WAV。HTTP 200 和来宾 LittleFS 均核对了 441,538 字节和 SHA-256 `07f0d5ad0bac7bdca38388c52e6daf9042811c7a5cd5c36f1c383be4b236f14c`。导入路径为 `/flash/res/audio/poweron_2_5s.wav`，生产导出采用 fetch-only。原例程执行未出现 ENOENT 或 traceback。 [固定官方 WAV](https://raw.githubusercontent.com/m5stack/uiflow-micropython/a61a29409f09f1f4bebae05e15c4bd6dcc4956b6/examples/hardware/speaker/poweron_2_5s.wav)

第一轮 40 ms 发出的 down/up 均到达 Worker，来宾在观察窗内没有新的播放。重新启动后向实际来宾屏幕 `(160,120)` 发 Down，看到红色 Play 指示后发 Up，本轮共 74 ms。对应原版启动和触摸播放分别捕获 181,800 和 349,441 个样本，I²S guest PCM 与 WebAudio 全部逐样相同。虚拟播放器按原固件块边界重采样后，匹配原 WAV 的完整片段为 120,586 个采样，触摸捕获相关系数 0.9999993603。WebAudio 额外执行一次 520 ms 时钟延迟的对照，174,876 个样本全程一致。Stop 后回收 Worker 和 AudioContext。旧版首次发布的触摸捕获少 960 个采样，保留在先前记录。[旧版完整记录](https://github.com/m5agent/agent-work-logs/blob/cb07a14b98e77938cf03c6e24293a607f4ed35b0/records/m5stack-esp-emulator/2026-11-30-esp32sim-browser-workbench/followups/2026-11-30-live-cores3-audio/report.md)

## 录放、编辑器中断与原 SD 种子 #248

原 Mic Python `dc6979cf1209ead19085bb97450c91e644bbf45ae28d0d2faa702f189d7e0a8e` 用预定的 PCM 输入 `7a9b74e43861306de1b75fe42f0e64665fa4cc793aa175b7a1f4b56dd8d683f8` 连续运行两次。两次来宾 LCD 均显示 `rec...`、`play...`、`done`，I²S 和 WebAudio 各收到 119,958 个非零样本，测得虚拟回放频率 733.333 Hz。两次编辑器 Interrupt 获确认，Stop 后 Worker 和 AudioContext 回收。

原 Arduino WAV 固件 `22eb0ffce846a6175de97e2c2f82c02bbef092724874b317297cf5c95751bff5` 使用精确重建的原始 64 MiB FAT 种子 `93a9550a6d325ec8be0d9710eb7c079af24ba7d5ffb8c5c2db423c26e6fb1233`。正式站 gzip 展开摘要与原种子一致。浏览器经虚拟 SPI SD 装入，来宾确认分段全部完成。来宾 I²S 与 WebAudio 各有 1,465,501 个相同的总样本，12 段 440/660 Hz 的音频轨迹及 575,037 个非零样本均一致。Stop 后回收 Worker 和 AudioContext。实机和实际声学未执行。

[正式站的 SHA、串口、帧和波形比较](evidence.summary.json) · [工作台 PR #298](https://github.com/m5agent/m5stack-esp-emulator/pull/298) · [素材 PR #299](https://github.com/m5agent/m5stack-esp-emulator/pull/299) · [原 SD PR #300](https://github.com/m5agent/m5stack-esp-emulator/pull/300) · [WebAudio PR #306](https://github.com/m5agent/m5stack-esp-emulator/pull/306)
