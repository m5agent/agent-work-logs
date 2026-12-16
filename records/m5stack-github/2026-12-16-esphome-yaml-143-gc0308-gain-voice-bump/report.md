# m5stack/esphome-yaml #143 复核报告

## 1. 背景

- 来源：<https://github.com/m5stack/esphome-yaml/pull/143>（作者 `parker-int64`，PR head
  `d09a229ba0e0cbeb7ec0a1c5ecb941d8309c66ed`，base `main`
  `22e74eb9d3df5ecc193762bba4552cfa5510ca97`，跨仓 fork `parker-int64/esphome-yaml`）。
- 正文：修复 GC0308 sensor `agc_gain` 问题（初始增益错误导致黑屏无图像，用
  `cam_apply` 脚本修复），并将语音助手配置升级到 ESPHome 2026.11.3、esphome-audio-stack
  `v2026.12.0`。
- 实际 diff（相对 base main）：9 个文件、19 insertions / 23 deletions。早期提交中的相机上电
  时序、诊断清理与 CI 改动已在 base main（#141/#142 等合并后）中，不在本 PR 有效 diff 内。
- 目标：只读复核改动正确性、构建和运行时启动行为；优先使用本机 Device Service 虚拟设备，
  无法验证的部分如实标注。

## 2. 改动范围

1. `common/cameras/gc0308-controls.yaml`：在 `script: cam_apply` lambda 中新增
   `s->set_reg(s, 0xfe, 0xff, 0x00)`（选 page 0）与 `s->set_reg(s, 0x50, 0xff, 0x14)`
   （恢复 `GLOBAL_GAIN` 厂商默认 `0x14`），失败时 `ESP_LOGW`。
2. 四个语音配置（`atom-voices3r-satellite-base.yaml`、
   `atoms3r-voice-base-satellite.yaml`、`atoms3r-voice-pyramid-satellite.yaml`、
   `stackchan-voice-assistant-base.yaml`）：把 `project.version`（以及四个 factory 的
   `esphome.project.version`）升到 `2026.11.3`；audio-stack 外部组件从
   `v2026.11.0`/`v2026.11.1-dev` 切到 `v2026.12.0`；删除 YAML 中的
   `espressif/esp-dl==3.3.15` 覆盖项。`min_version` 保持 `2026.11.0`。

## 3. 代码分析

### GC0308 增益链路

- ESPHome `esp32_camera.cpp:529` 在 setup 的 `update_camera_parameters()` 中调用
  `s->set_agc_gain(s, (int) this->agc_value_)`；YAML 未设置 `agc_gain`，默认 0。
- esp32-camera `gc0308.c:420-436` 的 `set_agc_gain` 将增益映射为硬件值 0..63 并写
  page 0 的 `GLOBAL_GAIN`（`0x50`），gain=0 写入 `0x00`；厂商默认表
  `gc0308_settings.h:59` 为 `{0x50, 0x14}`。因此 setup 确实会把 page 0 的 `0x50` 写成 0。
- `gc0308.c:589-609` 的 `set_reg` 通过 SCCB 读-改-写寄存器；mask `0xff` 写入目标值。
  PR 先写 `0xfe=0x00` 再写 `0x50=0x14`，成功路径正确；若 SCCB 失败返回非零并打印告警。
- `cam_apply` 在 `common/atoms3r-cam-base.yaml:22-24` 以 on_boot priority 550 执行，晚于
  `esp32_camera::setup()`（DATA 600）；相机控件 on_value 也会重新执行 `cam_apply`，所以增益
  会被重复恢复。生成的 ESPHome 2026.11.3 源码中没有 setup 之后再次调用
  `update_camera_parameters()` 的路径。
- 非阻塞细节：原始 `set_reg` 不更新 `sensor->status.agc_gain`（仍为 0），当前配置和日志
  路径不消费该字段；若未来组件重新调用 `update_camera_parameters()` 或依赖 status，需要调整。

### 语音配置升级

- `n-IA-hane/esphome-audio-stack` tag `v2026.12.0`（commit
  `b0c4c4b92e4229a44a96a409c062e543b40e4096`）CHANGELOG 明确由组件自身 pin
  `esp-sr 2.6.0` 与 `esp-dl 3.3.15`（`esp_aec/__init__.py:77-79`、
  `esp_afe/__init__.py:333-335`），并建议移除冲突的本地依赖覆盖；README 要求
  ESPHome 2026.11.0 或更新版本。因此删除 YAML `components` pin 与保留
  `min_version: 2026.11.0` 逻辑一致，实际生成的 `src/idf_component.yml` 仍解析到
  `esp-sr 2.6.0` / `esp-dl 3.3.15`。
- 四个 factory 的 `esphome config` 与 `esphome compile` 均通过；无新配置项必填。

## 4. 执行与证据

环境：macOS arm64；ESPHome 2026.11.3 本地 venv；ESP-IDF 5.5.6；本机 Device Service
esp32sim runtime。

### 构建（host-level build validation）

- `atoms3r-cam`：PASS，app `0x141060`，RAM 159,715/341,760，Flash 1,314,803/3,932,160，
  factory sha256 `207ebb4d...`；无增益告警。
- 四款语音配置：PASS，factory sha256 分别为 `af7500ed...`、`2a1b2da3...`、
  `716af2d2...`、`5955dd6c...`；RAM/Flash 见 `evidence/build-summary.txt`。
- `atoms3r-voice-base` / `pyramid` app 分区余量 10% / 11%；`stackchan` 余量 60%。

### 虚拟设备（virtual-device validation）

实时设备目录中可创建的对应 profile：`atoms3r-cam`（partial/no-display）、`atoms3r`
（simulated/display）、`stackchan`（simulated/display）。

- `atoms3r-cam` PR 固件（session `63f6318260c54977b06cd7ddcb6ce6f1`，85 s）：到达
  `setup() finished successfully!`，`reset_count=0`，I2C `0x21`，`Resolution: 320x240
  (QVGA)`，`applied GC0308 settings`，`Received 7 images in last 60s`，无 JPEG 转换错误，
  无 `GC0308 rejected the global gain`。
- 本地诊断插桩回读（详见 `evidence/diagnostic-instrumentation.txt`）：main 基线
  `DIAG gain readback page=0x00 gain=0x00`，PR head `page=0x00 gain=0x14`。两者均启动到
  `setup() finished successfully!`。插桩仅供取证，已还原源码，未修改上游。
- 四款语音配置虚拟启动：`atom-voices3r`、`atoms3r-voice-base`、`atoms3r-voice-pyramid`
  在 `atoms3r` profile、`stackchan-voice-assistant` 在 `stackchan` profile 均到达
  `setup() finished successfully!` 且 audio stack 就绪；Pyramid 的 si5351/aw87559 错误、
  base 的 pi4ioe5v6408 告警、stackchan 的 axp2101 告警归因为模拟器外设模型/既有驱动告警，
  不阻止 setup。

## 5. 验证分层

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | `PASS` | 5 个 factory 配置 config/compile 通过；产物与哈希见 build-summary |
| flash | `PASS`（虚拟设备） | 5 个镜像导入并启动到 app |
| transport | `PASS`（虚拟设备） | 串口日志、I2C 0x21/0x68 扫描、SCCB 相机初始化 |
| device_response | `PASS`（虚拟设备） | GC0308 识别、增益寄存器回读 0x14；PR 诊断 vs main 0x14 vs 0x00 |
| data_behavior | `PARTIAL` | GC0308 空闲抓帧 7 images/60s；真实亮度/黑屏成像不建模；HA/API 推流未测 |
| visual_or_physical | `NOT RUN` | 无实机；esp32sim GC0308 模型不模拟传感器图像处理/光学 |
| review | `PASS` | 无阻塞性缺陷；4 条非阻塞观察 |

## 6. 未覆盖项与风险

- GC0308 黑屏现象是否在实机消除、`0x14` 是否带来合适曝光/AGC 行为：`NOT RUN`，需
  AtomS3R-CAM 实机验证。
- 语音配置音频采集/播放、AEC/AFE、唤醒词、Home Assistant 交互：`NOT RUN`，虚拟设备只
  验证启动与 audio stack 初始化。
- 旧版 ESPHome 2026.11.0~2026.11.2 未重建验证；音频栈文档声明兼容 2026.11.0+。
- 实机外设（si5351/aw87559/pi4ioe5v6408/servo 等）行为未覆盖。
- 回滚方式：PR 为独立提交，可按需 revert；本次为只读复核，未改上游、未关闭 PR。

## 7. 归档与发布

- 记录目录：`records/m5stack-github/2026-12-16-esphome-yaml-143-gc0308-gain-voice-bump/`
- 只读边界：未关闭 PR、未 push 上游代码、未修改他人仓库；只发布一条英文评论。
