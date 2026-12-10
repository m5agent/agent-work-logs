# Tab5 原生音频、SDMMC 与默认路由 独立评审

## 背景与范围

实现方提交了 fork [PR #63](https://github.com/m5agent/esp32sim/pull/63) 与平台
[PR #459](https://github.com/m5agent/m5stack-esp-emulator/pull/459)。前者为 Tab5
服务侧立体声采集增加 I2S0 选择；后者把 Tab5 默认路由从退役的 QEMU 切到
esp32sim，并为两份 Arduino 音频夹具和 UserDemo 做精确固件准入、开放 SDMMC
媒体能力。评审未使用实现方的运行实例，另建隔离 Device Service 和运行时构建。

## 评审结论

### 1. Tab5 默认路由与 409

`create_session` 在 `platform/tools/device_service.py:14615-14618` 对 Tab5 固定
选择 `esp32sim`，与请求是否携带 SD/音频/Unit/实时编程无关。旧
`_default_tab5_runtime` 已删除。未支持字段在租约、固件准备和后端身份校验之前
被拒绝：

- `device_service.py:14656-14661`：`audio_capture`、`runtime_env`、
  `device_identity`、`nvs`、`uiflow_startup` → `409 not_supported_on_runtime`；
  `storage.filesystem` → `409 filesystem_fixture_not_supported`。
- 检查位于 `usb_msc_image_artifact_id` 检查和 `native_board`/`worker` 之前，
  未分配租约或上传夹具；独立 HTTP 复测每次请求后 `active_lease_count=0`。
- `get_device_capabilities` 对原生 Tab5 报告 `default_mode=esp32sim`、
  `backend=esp32sim-esp32p4`、`machine=m5stack-tab5-auto`，并按运行时 `sd-media`
  特征报告 `fixtures.sd={eligible, sdmmc, write_stamp}`；资产缺失时为
  `backend_unavailable`/`files_missing`，创建时返回 `503 backend_not_ready`。
- 平台文档 `docs/device-service-api.md`、OpenAPI、迁移表和 API sweep 清单与新
  行为一致；OpenAPI 摘要由合并后的文件重新计算。

显式 `runtime=qemu`/`esp-emu` 仍进入文档化的旧通道，不属“静默”选择；QEMU
资产退役时该请求会失败关闭。

### 2. 发现的其它 QEMU 回退

以下路径在省略 `runtime` 时仍会自动选择 QEMU（`device_service.py`，最终平台
head `b4635c3c` 行号）：

| 位置 | 条件 | 普通请求可命中 |
| --- | --- | --- |
| `14618` | 任意设备的 `uiflow_startup` → `qemu-wifi` | 是；官方 UIFlow2 云启动 |
| `14623-14632` | StickS3/StopWatch 的非 restricted `network`；StickS3 `wifi_monitor_fixture`；`runtime_env`/`device_identity`/`nvs`；`storage.filesystem`；不在 REPL 设备的 `uiflow-live` | 是（前五项）；最后一项当前无支持设备命中 |
| `14636-14639` | NanoC6 `nanoc6-hci-ble` → `qemu-ble`；Nesso N1 unified → `qemu-unified` | 是；文档化 BLE profile |
| `14644-14645` | 显式 Tab5 `runtime=esp-emu` → `qemu` 别名 | 仅显式旧选项 |
| `13684` | `M5_SERVICE_LEGACY_REVIEW_CATALOG=1` 时审查目录把 Tab5 默认报成 `qemu` | 审查工作流能力字段与创建路径不一致 |

这些请求随后因 QEMU 资产缺失得到 `503 backend_not_ready`，不会成功执行，但
用户看到的是后端缺失而不是字段级 409。按任务要求未在本 PR 修复，已在
`docs/project-backlog.md` 增加 **SVC-04**，逐项列出改为租约前 409 或补
esp32sim 夹具的验收条件。

### 3. 运行时改动

fork 改动仅两处：

- `cli/src/lib.rs`：`service_stereo: Option<usize>`，`--service-stereo` 仍选
  I2S1，新增 `--service-stereo-i2s0` 选 I2S0；usage 校验仍要求 Tab5/P4 服务会话。
- `esp32p4/src/soc.rs`：`setup_p4` 只给被选控制器分配 `stereo_pcm`；
  `service_stereo_audio`/`restart_service_stereo_audio` 优先读取已分配的
  控制器；P4 复位保留两个控制器的采集向量。

采集仍发生在 `esp32p4/src/bus.rs` 的 `i2s_tx`：从访客 GDMA OUT 描述符读取
I2S TX 字节，按 `stereo_slots()` 解码左右槽，并受板级 codec/GPIO 使能门控。
没有 Python/主机层伪值或旁路。I2S0/I2S1 的寄存器与 DMA 行为未改变；选择只
决定服务侧取样哪个控制器的 TX 流。Tab5 codec 的 ES8388/ES7210 门控沿用既有
模型。

平台侧 `TAB5_ESP32SIM_I2S0_FLASH_SHA256S` 只包含 `speaker-1-corrected` 与
`mic-1` 两个精确 SHA；其它固件申请 `speaker_capture` 会得到 409，而不是退回
QEMU。`spawn_command` 只追加一个 `--service-stereo` 或
`--service-stereo-i2s0`。

### 4. SDMMC

平台把 Tab5 的会话镜像接到 esp32sim SDMMC 槽位 0；运行时同一镜像也暴露给
板载 SPI 卡模型。复测先用 Arduino `microsd-1` 经 SPI 写入
`/WriteTest.txt`，停机导出镜像，再用 SDMMC 探针从同一镜像精确读回 39 字节，
并在运行时日志和 `controller-report.json` 核对槽 0 的 `CMD17` 与读取字节。
会话镜像大小必须为非零 512 KiB 倍数，错误容量在创建时拒绝。

## 独立复测

环境：macOS arm64，独立本机 Device Service（自有端口/状态目录/控制凭据），
运行时由 `bootstrap-esp32sim-runtime.py` 从 fork 合并提交 `10f35f29` 构建。

| 用例 | 结果 |
| --- | --- |
| `speaker-1-corrected` `2db431bf…` | PASS；48 kHz 立体声，左槽 10/8/6/4/2 kHz，右槽峰值 0 |
| `mic-1` `89d1f4fd…` + 4 槽 48 kHz 733 Hz WAV | PASS；REC→PLAY，回放 27 窗口、中位数 730 Hz |
| `mic-1` 静音 WAV | PASS；两槽 0 个有效窗口 |
| `microsd-1` SPI 写入 → SDMMC 探针 | PASS；39 字节、5 个 `CMD17`、2,768 B、`TAB5_SDMMC_SPI_FILE_OK` |
| 六个旧选项 | 均 409，字段名正确，租约 0 |
| 默认 Tab5 UIFlow2 `uiflow-live` | `cloud_egress=granted`；`REVIEW_MQTT_REPLY 20020005` |

运行时身份：`10f35f29`，P4 二进制 `96760f6d…`，service patch `61b52cbb…`，
ROM `948f2c7d…`，board `m5stack-tab5-auto`。逐项哈希见
`evidence/summary.json`。

## 回归与合并

- Fork：`cargo clippy --workspace --all-targets -D warnings` 与 wasm Clippy
  通过；`cargo test --release --workspace --include-ignored --skip external_`
  为 2,332 passed / 0 failed（162 组）；VQ 48 项通过；证据隐私检查通过。
- 平台：Node 22 下全量 `2,693` 项通过（11 跳过）；Node 契约、四个生成校验器、
  `startup_timing/test_prepare.py`、`compileall`、`git diff --check`、
  `check_pr_scope.py` 通过。Node 26 仍因 `--experimental-default-type=module`
  被移除而使 4 项契约失败，按环境约定改用 Node 22。
- 合并前后共 rebase 四次：平台 #455、#456、#457、#458 先后进入 main，fork #61
  先于 #63 合并。冲突集中在 Tab5 文档段、生成的 `project-snapshot.md`、
  运行时锁、API sweep 契约摘要和 `device_service.py` 的 USB MSC/409 检查；
  均保留双方功能后重新生成。`device_service_esp32sim.spawn_command` 合并为同时
  支持 `stereo_capture_i2s0` 与 `usb_msc_image`。
- Fork 合并提交 `10f35f29`，树与复跑头 `d77fc5fb` 相同；标签
  `m5-milestone-tab5-audio-sd-20261211`。平台锁重绑到 `10f35f29`（其包含 #
  61 的 USB MSC 与 #63 的音频改动），并记录本重复测。
- 平台合并提交 `92f5e0d2`，合并树与复跑头 `b4635c3c` 相同；PR CI 全绿。

## 清理

删除了实现方与本评审的四个 worktree（`t5-tab5-audio-sd`、
`t5-tab5-audio-runtime`、`rev-tab5-audio-sd`、`rev-tab5-audio-runtime`）及已合并
的本地分支；只保留本记录和实现方原始证据归档。未停止或改动其它 agent 的
worktree/进程。

## NOT RUN

- 物理 Tab5、声学与 SD 电气行为、浏览器 WASM 来宾。
- 默认 Tab5 会话上的 Port A Unit、98TAB5/M5TabOS 复测。
- UserDemo Music Test 的 I2S1 播放复跑（实现方证据保留；同一选择器由 fork
  单元测试和平台 `spawn_command` 测试覆盖）。
- 线上部署与真实云端配对。
