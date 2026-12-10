# Tab5 原生音频、SDMMC 与默认路由 独立评审与合并

- 日期：`2026-12-11`
- 结果：`PASS`（虚拟设备验证 + 代码评审）
- 工作类型：`pr_review`
- 问题来源：fork [PR #63](https://github.com/m5agent/esp32sim/pull/63) / platform [PR #459](https://github.com/m5agent/m5stack-esp-emulator/pull/459)
- 源码版本：平台 `m5stack-esp-emulator @ b4635c3c`（合并为 `92f5e0d2`）；运行时 `esp32sim @ 10f35f29`（tag `m5-milestone-tab5-audio-sd-20261211`）
- 环境：macOS arm64，独立本机 Device Service（回环端口未公开），虚拟设备验证

## 结论

评审通过并合并。Tab5 普通会话省略 `runtime` 时统一使用 esp32sim；未支持的
`audio_capture`、`runtime_env`、`device_identity`、`nvs`、`storage.filesystem`
和 `uiflow_startup` 在分配租约前返回带字段名的 409。运行时按精确固件 SHA 为
两份 Arduino 夹具选择 I2S0、为 UserDemo 保留 I2S1，PCM 仍来自来宾 I2S TX
DMA 与 codec 门控，没有主机侧注入旁路。SDMMC 槽位 0 与板载 SPI 卡共用同一
会话镜像。

独立复测在合并运行时 `10f35f29`（P4 二进制 `96760f6d…`）上通过：
`speaker-1-corrected` 的左槽仍为 10/8/6/4/2 kHz、右槽为零；`mic-1` 回放
中位数 730 Hz（27 个有效窗口），静音对照为零；SPI 写入的 39 字节
`WriteTest.txt` 经 SDMMC 精确读回（5 个 `CMD17`、2,768 B）；六个旧选项
均 409 且租约保持 0；默认 Tab5 UIFlow2 会话 `cloud_egress=granted` 并经
MQTT 收到 `20020005`。未发现阻断合并的缺陷。

## 关键证据

- 运行时：`10f35f29`，P4 二进制 `96760f6dbc3a2c40321b917edf231415b98f512c9c3b57afad9cbace4228b451`，service patch `61b52cbb…`，ROM `948f2c7d…`。
- 扬声器：48 kHz 双声道，左槽 `[10000, 8000, 6000, 4000, 2000]` Hz，右槽峰值 0。
- 麦克风：四槽 48 kHz、733 Hz 注入，触摸 REC→PLAY，回放中位数 730 Hz；静音对照双槽 0 窗口。
- SDMMC：镜像 `b0996fda…`，文件 39 字节 SHA-256 `c53d5c57…`，控制器 37 命令、2,768 B、槽 0 五个 `CMD17`。
- 路由：六组 409 错误码与字段名见 `evidence/summary.json`，每次请求后活动租约 0。
- 云端：`REVIEW_WIFI True`、`REVIEW_DNS_VENDOR 104.208.113.224`、`REVIEW_MQTT_CONNECTED`、`REVIEW_MQTT_REPLY 20020005`，DoH 解析器序号 1。
- 回归：平台 `2693` 项通过（11 跳过，Node 22）；fork `2332` 项 Rust 测试、native/wasm Clippy、VQ 48 项；Node 契约、四个校验器、`git diff --check`、`check_pr_scope.py` 通过。

## 文件

- `report.md`：完整评审、遗留 QEMU 回退清单、复测、rebase 与合并记录
- `run.json`：结构化记录
- `evidence/summary.json`：运行时、固件、PCM、控制器、409 与云端标记的有界摘要

## 未覆盖项

- 物理硬件、声学/SD 电气、浏览器 WASM 来宾：未运行。
- 默认 Tab5 会话上的 Port A Unit 与 98TAB5/M5TabOS 复测：未运行；本轮只验证路由与既有能力。
- UserDemo Music Test：实现方证据保留；本轮未重跑 I2S1 播放（其代码路径由同一
  `--service-stereo` 选择器和 fork 单元测试覆盖）。
- 线上部署：按任务要求未执行。
