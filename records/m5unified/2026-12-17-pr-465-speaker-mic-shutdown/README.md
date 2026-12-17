# M5Unified #465 评审：录音中关闭 Speaker 保留共享供电、begin() 失败回收

- 日期：`2026-12-17`
- 结果：`PARTIAL`
- 工作类型：`pr_review`
- 问题来源：https://github.com/m5stack/M5Unified/pull/465 （作者 `ainyan03`）
- 源码版本：`m5stack/M5Unified` base `21b31e49cc105870e8b937592fd502a9a41e2484`，PR head `4dc3bf696a51e787ff8272f093293f1b75180e14`；`m5stack/M5GFX` `0.3.1` @ `fcb8c9705f3dde43584fa2d071e2e93cf5cd801f`
- 环境：本机 Device Service，`esp32sim` 虚拟设备（`papercolor`、`stopwatch`、`chain-captain`、`tab5`）；Arduino-ESP32 3.3.13，`arduino-cli` 1.6.0

## 结论

改动正确，未发现阻塞问题。两处修复都在对应虚拟设备上复现了修复前的缺陷并验证了修复后行为：PaperColor 录音中 `Speaker.end()` 不再拉低共享 codec 使能 GPIO45；ChainCaptain 录音中 `Speaker.end()` 不再拉低 M5IOE1 G5 音频供电；StopWatch 的 `Speaker.begin()` 因 I2S 端口被占用或输出引脚无效而失败后功放使能立即关闭；Tab5 上使能回调返回 false 时不再遗留已分配的 I2S 通道。结论覆盖到 `virtual-device validation` 加 `code-level verification`；实机 `hardware validation` 为 NOT RUN。

## 关键证据

- 构建或运行：PR / base 各 4 个目标构建，Arduino-ESP32 3.3.13；PR CI 36/36 SUCCESS。
- 产物或部署：merged BIN SHA256 见 `evidence/build.txt`。
- 实机或服务执行：
  - PaperColor：base 在 `Mic.begin()` 后调用 `Speaker.end()`，GPIO45 由 `en=1 out=1 in=1` 变为 `en=1 out=0 in=0`；PR 保持 `en=1 out=1 in=1`，GPIO46 被拉低。
  - ChainCaptain：base 在录音中调用 `Speaker.end()` 后 M5IOE1 G5 写值由 1 变 0；PR 保持 1；随后 `Mic.end()` + `Speaker.end()` 时归 0。
  - StopWatch：`Speaker.begin()` 因 I2S 端口被占用或 `pin_data_out=-1` 失败后，base 的功放使能 G10 仍为 1，PR 立即变为 0；G3 音频供电保持 1；正常 begin/end 行为不变。
  - Tab5：使能回调返回 false 导致 `Speaker.begin()` 失败后，base 仍占用 I2S0，外部 `i2s_new_channel` 返回 `ESP_ERR_NOT_FOUND`（261）；PR 返回 0（可分配）。
- 日志、测量或协议：`evidence/serial-*.txt`；会话 ID 见 `run.json`。

## 交付

- GitHub 评论（英文，唯一一条）：https://github.com/m5stack/M5Unified/pull/465#issuecomment-7797002238
- PR 保持 `OPEN`，未关闭、未 push 代码、未改动作者仓库。

## 文件

- `report.md`：完整报告
- `run.json`：结构化记录
- `evidence/`：原始串口日志、构建元数据
- `patches/0001-pr465.diff`：PR 完整 diff（对 base `21b31e4` `git apply --check` 通过）
- `code/probe_s3.ino`、`code/probe.ino`：可重建探针（S3 与 P4）

## 未覆盖项

- `hardware validation`：NOT RUN。本机无对应实机；真实麦克风 PCM（全零/咔哒声）、ES8311/ES7210 模拟声学与电气行为均未测。
- 录音音频内容：NOT RUN。虚拟设备证据是共享使能/供电引脚与 I2S 端口状态，未采集或比对 PCM 波形。
- `Mic.begin()` 与另一任务 `Speaker.end()` 并发竞态：NOT RUN；作者在正文已声明该窗口仍存在。
- 自定义 `pin_bck` / 自定义 I2S 配置与 ChainCaptain 的 IR/模拟音频路径：NOT RUN。
- 本地 ESP-IDF 组件构建：NOT RUN（由 PR CI 覆盖）。
