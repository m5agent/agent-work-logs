# M5Unified #454 评审：`M5.Buzzer` 的内部扬声器与 CoreMatrix PWM 提示音

- 日期：`2026-11-27`
- 结果：`PARTIAL`（`virtual-device validation` + `code-level verification`；
  真实硬件声学/电气、CoreMatrix PWM 运行时为 `NOT RUN`）
- 工作类型：`pr-review`
- 条目：[m5stack/M5Unified#454](https://github.com/m5stack/M5Unified/pull/454)，
  作者 `ainyan03`，英文，OPEN；评审前 comments / reviews 均为 0
- 源码：`m5stack/M5Unified` PR head `9ad1c39369964e8d723c535ae0fc77712e01401a`
  （base `1080b50452db2ba323fad2c37e9711e1fbf2fbc8` = develop）；9 文件 +471/-40
- 依赖：`m5stack/M5GFX` `603092aab60e32fadd1d73abd472068a35e189e8`（0.3.0）
- 环境：macOS arm64；`arduino-cli 1.6.0` + `esp32:esp32@3.3.13`；
  本机 review Device Service 的 `cardputer-adv` profile
  （QEMU ESP32-S3，`m5cardputeradv`，board 24，8 MB flash，无 PSRAM）；
  ESP-IDF v6.1 本机 esp32c61 构建（见 `evidence/c61-build.txt`）

## 结论

未发现阻塞问题。PR 的公开 API 契约、第九路 mixer 的隔离、以及 Buzzer 音在 I2S
输出上的频率/时长都在虚拟设备上成立；`Speaker.stop()` / `Speaker.end()` 的语义与
PR 描述一致。

两条耗时断言在虚拟设备上失败（`M5.Buzzer.isPlaying()` 在首音后约 1.1 s 才转 false），
但同一次采集里的 PCM 显示 150 ms 音确实只有 149.5 ms；原因是该 profile 的惰性
`Speaker.begin()` / I2S 冷启动远慢于实时，不是库的缺陷。已把它作为虚拟设备限制记录，
没有计入 PR 失败。

评论提出的都是非阻塞项：

1. CI 只编译 `examples/Test/build_test`，该测试没有加入 `M5.Buzzer` 调用；新增示例也不在
   CI 编译范围内。建议在 `test_speaker()` 旁加一个 `test_buzzer()`，让全部矩阵（含 C61）
   编译到新 API 的调用点。
2. 新示例没有加入 README 的 Basic 示例列表。
3. 最新提交压缩了头文件注释，删掉了几个对使用者有实际影响的操作性说明：麦克风/扬声器
   共享资源时需要先停止录音；CoreMatrix 上 `M5.update()` 和 `stop()` 也会访问共享 I2C，
   不只是 `tone()`；sleep/power-off 停止后不会恢复。建议至少恢复这几句的简短版本。
4. `Buzzer_Class.inl` 的 “Keep the input rate within the output rate” 注释在 4 点表底线
   不成立（48 kHz 下 15 kHz 会得到 60 kHz 输入，仍被接受）；可选修正注释或把上限收到
   `sample_rate/4`。

## 关键证据

同一 PR head 构建的 Cardputer-ADV 合并镜像（8 MB），虚拟设备启动后 `board=24`、
`enabled=1`：

| 检查 | 结果 | 证据 |
| --- | --- | --- |
| 参数拒绝（0 Hz、0 ms）且不改变当前音 | PASS | `serial-full.txt` |
| 连续音启动 / `isPlaying()` | PASS | `serial-full.txt` |
| Buzzer 播放时公共通道计数与 `Speaker.isPlaying()` 保持 0 | PASS | `serial-full.txt` |
| 有限音 150 ms 的实际 PCM 时长 | PASS | 299 个 24-sample 半周期 = **149.5 ms**（48 kHz） |
| 2 kHz 音的实际半周期 | PASS | 12 samples × 48 kHz = **2000 Hz** |
| 公共通道单独（2400 Hz） | PASS | DFT 2400 Hz = **1903**，2000 Hz = 0 |
| 公共通道 + Buzzer 2 kHz 同时 | PASS | 2000 Hz = **5130**，2400 Hz = **1903**；两路都在 PCM 中 |
| 停止 Buzzer 后公共通道继续 | PASS | 2000 Hz = 0，2400 Hz = **1903** |
| `Speaker.stop()` 不影响 Buzzer | PASS | `serial-full.txt` |
| `Speaker.end()` 停止 Buzzer | PASS | `serial-full.txt` |
| 冷启动下的 `isPlaying()` 耗时 | PARTIAL（虚拟设备限制） | 首音 idle 用时 1134 ms；热管线后的 stop 用时 16 ms |
| CoreMatrix / C61 PWM 运行时 | NOT RUN | 本机目录没有 CoreMatrix/C61 profile |
| 真实硬件声学、增益、电气 | NOT RUN | 无硬件；作者的实机结果未复现 |

## 文件

- `report.md`：完整评审报告、代码走查、PCM 方法和未覆盖项
- `run.json`：结构化记录
- `evidence/serial-full.txt`：API 契约与隔离检查串口全文
- `evidence/serial-timing.txt`：冷启动/热停止计时串口全文
- `evidence/serial-mixing.txt`：公共通道 2400 Hz + Buzzer 2000 Hz 混音检查串口
- `evidence/pcm-*.pcm`：三份 I2S 原始采集（mono s16le 48 kHz）
- `evidence/pcm-analysis.txt`：频率、时长与混音的数值结果
- `evidence/build.txt`：工具链、FQBN、sketch/固件 SHA-256
- `evidence/c61-build.txt`：ESP-IDF v6.1 esp32c61 本机构建摘要
- `evidence/pr454.diff`、`evidence/pr454-status.json`：被评审的 diff 与条目状态
- `code/`：三个探针 sketch 与两个分析脚本

## 未覆盖项

- 真实硬件上的声音、响度、失真、功放增益与电气行为；
- CoreMatrix 的 IOE1 PWM/G2 实际时序、掉电和睡眠行为（无 C61/CoreMatrix profile）；
- 其余 40+ 板卡的 `internal_spk` 选择分支（只做了代码走查）；
- PC/SDL 构建、长稳、并发 `tone()`/`stop()`、音量/主音量行为；
- Arduino C61 构建（Arduino-ESP32 3.3.13 无 C61 board；C61 由 IDF 6.1 构建覆盖）；
- 作者在 Basic / StickCPlus2 / CoreS3 SE / CoreMatrix 上的实机结果未复现。
