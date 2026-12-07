# StackChan PR #145 AI.AGENT 语音解码/AFE 任务绑核复核

- 日期：`2026-12-07`
- 结果：`REVIEW`
- 工作类型：`pr_review`
- 问题来源：https://github.com/m5stack/StackChan/pull/145
- GitHub 回复：https://github.com/m5stack/StackChan/pull/145#issuecomment-7470724726
- 源码版本：`m5stack/StackChan @ 9d7543d3b1048df52fd3485b09894e5fdedbc014`（PR head；base `28b9f0c8bd6acd81cb3c70f1a93c3e373b39d400`，v1.6.2）；依赖 `78/xiaozhi-esp32 @ v2.5.2`（`49b4380b3faa0ceadd28a3e78aaf0f311c46c57e`）
- 环境：macOS；StackChan PR head 与 xiaozhi v2.5.2 只读 clone；本机 ESP-IDF 6.1 源码；Device Service 设备列表 `GET` 只读查询，未创建会话、未使用账号凭据

## 结论

PR #145 在 `firmware/patches/xiaozhi-esp32.patch` 中把 `opus_codec` 与 `audio_afe`（AFE fetch）显式绑定到 core 1，unicore 构建保持
`tskNO_AFFINITY`。代码层面复核未发现阻塞问题：

- 内层补丁可干净应用到 `xiaozhi-esp32 v2.5.2`，StackChan 侧只改 patch 文件（`+58/−0`），既有段落未动。
- 两个任务的优先级（2 / 3）与栈大小（`2048 * 12` / `kProcessingTaskStackSize`）未变。
- ESP-IDF 6.1 的 `_frxt_coproc_exc_hook` 明确把未绑定任务在首次协处理器异常时固定到当前核，与作者给出的根因一致。
- AFE 分支中 `audio_input` 原本已绑定 core 0（priority 8）；`audio_afe` 与 `opus_codec` 同置 core 1 与作者测量到的放置一致。
- `audio_output` 仍未绑定，但其路径为纯整数 PCM → I2S，不触发 FPU 钩子，当前不需要同样处理。

因此本记录支持“改动正确、风险可控”的代码层结论；**不能**代替作者的单机听感与解码时延测量。
证据等级为 **code-level verification**；硬件与虚拟设备均 `NOT RUN`。

## 关键证据

- 补丁应用：`git apply --check` 与 `git apply` 均在 v2.5.2 干净通过；patch sha256
  `021a4af1…d3f1`，`evidence/patch-apply.txt`。
- 行号（应用补丁后）：`main/audio/audio_service.cc:163-179`（`opus_codec`）、
  `main/audio/engines/afe_audio_engine.cc:222-237`（`audio_afe`）、
  `main/audio/audio_service.cc:125-133`（既有 `audio_input` 绑 core 0），`evidence/source-refs.md`。
- IDF 机制：`components/freertos/FreeRTOS-Kernel/portable/xtensa/portasm.S:748-756`
  （`CP operations are incompatible with unpinned tasks…`）、`port.c:68-71`、
  `task.h:517-524`（静态绑定 API 签名）、`esp_additions/freertos_tasks_c_additions.h:161`
  （允许 `tskNO_AFFINITY`），`evidence/idf-fpu-pinning.txt`。
- 条目状态：OPEN、作者 `serialx`、`FIRST_TIME_CONTRIBUTOR`、0 评论 / 0 review；
  作者在 `03:15:13Z` force-push 了同一补丁（head `9d7543d3`，patch sha256 未变），`evidence/pr145-metadata.txt`。
- 作者实机数据（仅引用，未复现）：launcher 路径 stall `245 → 7`，解码中位 `61 ms/60 ms` 帧，
  core 1 播放时约 `28%` idle。

## 文件

- `report.md`：完整复核报告
- `run.json`：结构化记录
- `evidence/patch-apply.txt`：补丁应用输出
- `evidence/idf-fpu-pinning.txt`：IDF 6.1 机制与 API 证据
- `evidence/source-refs.md`：改动与相邻代码位置
- `evidence/pr145-metadata.txt`：条目状态、head、检查结果

## 未覆盖项

- **硬件验证 `NOT RUN`**：没有 CoreS3 / StackChan DUT 与 xiaozhi agent 会话，不能复现听感、stall 计数或 CPU 占用。
- **虚拟设备验证 `NOT RUN`**：本机存在 `stackchan` profile（esp32sim、simulated 外设、ILI9342C 320×240），
  但该观测需要 live AI.AGENT（MQTT/UDP）回复流与逐核 CPU 统计；没有 xiaozhi 会话时无法产生 Opus 解码负载，
  因此不能确认或否定断续改善。
- **固件构建 `NOT RUN`**：本机有 ESP-IDF 6.1，但未拉取 xiaozhi 依赖并完整构建；作者已在其机器完成构建和实机测试。
- **unicore 运行时 `NOT RUN`**：单核分支只做了 API 契约核对（IDF 单核忽略 `xCoreID`、允许 `tskNO_AFFINITY`）。
- **作者数据未独立复现**：stall 计数、中位解码时间、听感均来自作者单机报告。
- 作者自述未测试回复打断与长回复（如 #140 的 92 s）；core 1 余量约 28% idle，属于中等。
