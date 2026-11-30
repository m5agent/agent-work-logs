# CoreS3 与 Cardputer-ADV 候选复验

2026-11-30 · virtual-device validation

esp32sim 候选分支 `m5/fix-issue-cores3-tab5`，本地提交
`696222b7062e51db6d4a8c119ffe2f698c40d0d8`。独立 Device Service 控制入口
以 `72b384d3233c37f9c236b5d1cea9808cdd16be36` 为基底，
加上本地接口修订 `1516ff7d2f022f8e69838f315351c106bdf7ced2`。
候选验证使用无额外 service patch 的锁定运行物。Rust release 构建使用 16 个
codegen units，LTO 关闭。浏览器使用本地静态站导出，Chromium 运行时和 ROM
均按清单校验。临时测试页经实际工作台的 `PublicBrowserRuntime` 和独立 Worker
加载镜像、提交输入、采集真来宾串口和帧，再观察 Worker 退出。

- **#273，PARTIAL。** 原 M5Switch Python 和 v2.5.3 原版应用在浏览器 esp32sim
  重放，`(158,106)` 为负对照。面板坐标 `(106,81)` 连续点击，checked 和
  unchecked 顺次输出，帧恢复到负对照的像素摘要。原 QEMU-WASM 工作台控制与 v2.5.5
  对照未在本分支复测。[浏览器证据](evidence/273-browser.summary.json)
- **#258，GPIO44 LEDC PASS。** 原 IR NEC 合并镜像经过 Device Service 和 Chromium
  WASM。每次捕获 136 个边沿，载波 37.987 kHz，两条串口命令和捕获的 NEC 帧吻合。
  从虚拟纳秒和归一化占空比生成解码器输入，保持原 37–39 kHz、±25% 脉宽和
  命令反码校验。8 位周期中 76/256 对应记录的 19456/65535。两次均通过
  `0x1111/0x34` 和 `0x1111/0x35`。例程使用 LEDC。RMT 只实现有界读取，
  此例未产生 RMT 帧，物理光学未测。候选分支未推送。
  [两套运行回执](evidence/258-gpio44.summary.json) ·
  [原严格解码器](https://github.com/m5agent/agent-work-logs/blob/3ed37218cdb7c559a1e310c9fcbf3f3641b33337/records/m5stack-esp-emulator/2026-11-25-docs-wasm-embed/followups/2026-11-25-cardputer-adv-ir-private-icount/code/check_ledc_nec.py)
- **#274，初次探针 PARTIAL。** 使用原 v2.5.3 应用分区内的 `LlmModule` 驱动及原 voice assistant
  preset。专项探针在无附件时等待，连接后实际产生 ping、version、reset 和五类
  StackFlow 工作项，fixture 驱动 KWS、ASR 和 LLM 回调，随后分离并 Stop。
  此次探针运行后，另行复测了原工程。fixture 为指定的文本，不执行模型推理，
  声学、音频输出和真机未测。[两套运行回执](evidence/274-stackflow.summary.json) ·
  [StackFlow 参考源码](https://github.com/m5stack/StackFlow/tree/6d71fc70f7c2ff2587c73ded06407d01c4cd20f1/doc/projects_llm_framework_doc)

## #274 原工程复测

在官方 UIFlow2 v2.5.5 用 File Operations 导入原 `llm_voice_assistant.m5f2`，
读取完整 Code Preview。2719 字节 Python 的 SHA-256 与 Issue 所列值完全一致。
在保持 v2.5.3 原应用分区的 CoreS3 上运行该 Python。Device Service 使用
`uiflow-live`，浏览器静态工作台将原程序放入合成 VFS，然后由
`PublicBrowserRuntime` 的 Chromium Worker 启动。

两条路径都先采集等待画面，再挂接 Port C UART2 上的 StackFlow 对端（TX17/RX18、
115200）。挂接后，原程序在串口输出 `[VoiceAssistant] Voice assistant ready`，
状态标签显示 `OK`。通过会话的 `module-llm` 输入传入
`Hello CoreS3` 和 `UART peer replied`，原程序的 ASR 与 LLM 回调将两条文本画到
屏幕。分离后再次提交文本，两条路径都拒绝。Device Service 的 ZIP 在会话停止前
下载并通过 CRC 检查，浏览器 Stop 回收了唯一的 Worker。
[原工程双路径回执](evidence/274-original-project.summary.json)

**原工程的连接与文本回调 PASS。** 语音模块的真机麦克风、推理与 TTS 播放未测。
候选分支和配套接口仍为未推送的本地提交。

## 候选回归与发布状态

release workspace 复测通过 2047 项，34 项依赖外部资产的 opt-in 测试未运行。
原生与 WASM clippy 通过。四个 sentinel 各对比三个基底和候选运行，每对的
指令数与串口摘要一致。CoreS3 文档套件 15/15，Cardputer-ADV 套件 11/11。

Tab5 的 #188 原 v2.5.4 专项也在此候选通过，USB Serial/JTAG 执行原 Python，
GT911 输入后串口输出 `TAB5_TOUCH 640 520 1`，帧发生变化。
完整 Tab5 批次 **NOT RUN**，执行器在第一个测试镜像
`firmware/touch-1/sketch.ino.merged.bin` 的预检中失败，未启动来宾。
该批次是 fork push 的前置条件，候选发布为 **BLOCKED**。
[回归与 Tab5 专项回执](evidence/fork-regression.summary.json)

归档省略会话标识和工作路径。固件、源码、运行物、波形边沿和 ZIP
通过哈希关联。候选使用两个独立运行边界，未做常驻服务部署。
