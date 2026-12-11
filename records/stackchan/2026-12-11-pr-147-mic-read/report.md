# StackChan PR #147：把 CoreS3 麦克风读取失败上报给音频输入循环

## 1. 背景

`m5stack/StackChan#140` 的评审把麦克风读取修复从播放试验中拆出，作者
`pkh31337` 提交了本 PR。PR 只改 `firmware/patches/xiaozhi-esp32.patch`，目标是在
`CoreS3AudioCodec::Read()` 中把“输入未启用、请求长度非正、驱动返回错误”这三种情况
返回 0，而不是继续返回请求的样本数。

旧行为的问题很直接：`Read()` 在输入未启用时完全不调用驱动，却返回 `samples`；驱动
报错时也只记录日志，仍返回 `samples`。`AudioCodec::InputData()` 用 `samples > 0`
判断成功，于是调用方会把未读取/未更新的缓冲区当作有效音频继续处理。

PR 的改动：

```cpp
int CoreS3AudioCodec::Read(int16_t* dest, int samples) {
    if (!input_enabled_ || samples <= 0) {
        return 0;
    }
    const int result = esp_codec_dev_read(input_dev_, dest, samples * sizeof(*dest));
    if (result != ESP_CODEC_DEV_OK) {
        ESP_ERROR_CHECK_WITHOUT_ABORT(result);
        return 0;
    }
    return samples;
}
```

## 2. 改动范围

对 `78/xiaozhi-esp32 v2.5.2`（`49b4380b`）分别应用 StackChan base patch 与 PR #147
patch，然后 `diff -r`：

- 只有 `main/boards/m5stack/core-s3/cores3_audio_codec.cc` 不同；
- 该文件 blob 从 `84c4af6118df…` 变为 `8d46b51765d7…`，与 PR diff 的
  `index 84c4af6..8d46b51` 一致；
- PR 只改 `Read()` 这一个 hunk，`+16/−2`（StackChan 仓库侧）。

补丁可干净 `git apply --check`，应用后也没有别的段落漂移。

## 3. Host-level test

把两个版本的 `Read()` 函数体逐字提取到 host harness，用 stub 的
`esp_codec_dev_read()` 和 `ESP_ERROR_CHECK_WITHOUT_ABORT` 执行。判定同时检查返回值、
驱动调用次数和驱动 length；disabled / zero / negative 三个用例要求不调用驱动。

| 用例 | main | PR |
| --- | --- | --- |
| 输入未启用，请求 160 | 返回 160，驱动 0 次，FAIL | 返回 0，驱动 0 次，PASS |
| `samples = 0` | 返回 0，但调用驱动 len 0，FAIL | 返回 0，不调用驱动，PASS |
| `samples = -5` | 返回 -5，调用驱动 len -10，FAIL | 返回 0，不调用驱动，PASS |
| 驱动返回 `0x10E` | 返回 160，FAIL | 返回 0，FAIL 路径被上报，PASS |
| 成功读 160 | 返回 160，PASS | 返回 160，PASS |
| 错误后立即成功读 160 | 160 → 160，FAIL | 0 → 160，PASS |

合计：main `1/6`，PR `6/6`；若只看五个单次用例，main 为 `1/5`，与 PR 正文的描述一致。
完整输出见 `evidence/host-test.txt`。

## 4. 固件构建

- ESP-IDF v6.1，`esp32s3`，16 MiB Flash，8 MiB PSRAM；
- `xiaozhi-esp32` v2.5.2 + StackChan PR patch，依赖与 `firmware/dependencies.lock` 一致；
- `idf.py build` 通过，`cores3_audio_codec.cc` 正常编译链接；
- PR 镜像：app `3,777,760 B`，assets `2,371,294 B`，merged `12,857,054 B`，
  SHA256 `7c46ae5a4ecf805d293206d98cd323b56ad7d8e27ecee9a01b0f36cf7295b528`；
  Device Service 导入后 firmware id `6c00858f…`。

为了做 A/B，另在本地构建树中只把 `Read()` 回退成 PR 前的函数体（其余 patch 段落不动），
增量重建得到 base 镜像：app `3,777,792 B`，merged SHA256
`c885d63eafbc62abab104a6ec63f3e026b7000e491112bcf6c38c0de49a66b2e`，firmware id
`6159850a…`。该回退只用于本轮测试，未修改作者仓库。

## 5. 虚拟设备 A/B

设备：本机 Device Service `stackchan` profile（esp32sim，`m5stack-stackchan`，
ESP32-S3，ILI9342C 320×240，ES7210 + I2S TDM RX 已建模）。两个会话都关闭网络，
使用同一个 3 s、440 Hz、16 kHz mono s16le WAV fixture
（`d7599881a3e28eb9578349a5a17e1ef8553c7be5d4d5521ff452cec6387cdd3b`）。

### 5.1 触发路径

启动后跳过首启欢迎页，进入 SETUP 卡片，滚动到 Hardware Test，打开 Microphone：

- 页面每秒调用 `Hal::getMicWaveformFrame()` → `AudioCodec::InputData()`；
- 按 Record Test 调用 `Hal::startMicTest()`，以 512 frame 为单位读满 3 s；
- 两者都走 `CoreS3AudioCodec::Read()`。

### 5.2 共同的驱动错误

打开 Microphone 页面后，两个镜像的串口都出现同一个 I2S TDM RX 读错误：

```text
I (88906) AudioCodec: Set input enable to true
ESP_ERROR_CHECK_WITHOUT_ABORT failed: esp_err_t 0xffffffff (ESP_FAIL) at 0x4207bf3f
file: "./xiaozhi-esp32/main/boards/m5stack/core-s3/cores3_audio_codec.cc" line 244
func: virtual int CoreS3AudioCodec::Read(int16_t*, int)
expression: result
```

base 版对应的是 line 240（旧函数体）与
`expression: esp_codec_dev_read(input_dev_, (void*)dest, samples * sizeof(int16_t))`。
这是虚拟模型的 I2S TDM RX 拒绝本次读取，不是物理音频测量；它恰好提供了 PR 要处理的
非 OK 返回路径。

### 5.3 可观测差异

| 观测 | PR head | base（旧 `Read()`） |
| --- | --- | --- |
| 波形采集失败日志 | 53 条 `mic waveform capture failed` | 0 条 |
| Record Test 失败上报 | `mic test captured no audio` | 0 条 |
| Record Test 时序 | start `319964 ms` → failure `320976 ms`（约 1.01 s） | start `252444 ms`；读数循环持续，未上报失败 |
| UI | 红色 “mic test captured no audio” | 停留在 “Recording...” |
| 串口 line 244/240 错误 | 66 条 line 244 | 142 条 line 240 |

base 的 142 条 line 240 覆盖了 3 s / 512 frame 的读循环（72000 / 512 ≈ 141 次）以及
波形更新的读；关键是这些读失败全部被 `Read()` 按成功返回，所以调用方没有看到任何
`captured no audio` 或 `mic waveform capture failed`。PR 在第一次失败后即返回 0，
`InputData()` 为 false，Record Test 立即结束并显示失败。

base 在读数循环后停在 `Recording...`，可能与读循环之后独立的 codec TX-open 路径有关；
本记录不把这一点归因给 PR 之外的代码，也不把它作为“旧代码会更慢”的结论，只使用
“没有读失败上报”这一直接差异。

### 5.4 截图与串口

- PR：`evidence/pr-session/01-setup-welcome.png`（欢迎页）、`02-launcher.png`
  （启动器）、`03-mic-page.png`（麦克风页）、`04-mic-test-failed.png`
  （红色失败提示）。
- base：`evidence/base-session/01-mic-page.png`、`02-recording-stuck.png`、
  `03-recording-stuck-later.png`。
- 串口摘录：`evidence/pr-session/serial-excerpt.txt`、
  `evidence/base-session/serial-excerpt.txt`。
- 汇总：`evidence/virtual-ab-summary.txt`。

## 6. 调用方链路

以 `78/xiaozhi-esp32@49b4380b` 为准：

- `AudioCodec::InputData()`：`int samples = Read(data.data(), data.size());`，
  只有 `samples > 0` 才返回 true（`main/audio/audio_codec.cc:21-27`）。
- `AudioService::ReadAudioData()`：`InputData()` 为 false 时立即返回，不刷新
  `last_input_time_`（`main/audio/audio_service.cc:195-230`，刷新在 `:237`）。
- `AudioInputTask()`：读失败后走既有的 `vTaskDelay(pdMS_TO_TICKS(10))`
  （`main/audio/audio_service.cc:329`），不会忙等。
- 电源超时路径仍在 `ReadAudioData()` 入口重新 `EnableInput(true)`
  （`:195-207`），所以“输入被关闭时返回 0”不会让输入任务永久卡死。

## 7. 判定

| 检查 | 结果 |
| --- | --- |
| 补丁可应用到 v2.5.2，且只改 `Read()` | PASS |
| Host test：base 1/6，PR 6/6 | PASS |
| 固件构建（ESP-IDF 6.1） | PASS |
| 虚拟设备启动、进入 Microphone 页 | PASS |
| PR 版在驱动读失败时上报并中止 | PASS（`captured no audio`，约 1.01 s） |
| base 版同一失败被当成成功 | PASS（无失败日志；用作 A/B 对照） |
| 物理 CoreS3/StackChan 音频 | NOT RUN |
| live AI.AGENT（MQTT/WS）链路 | NOT RUN |
| 虚拟模型 TDM RX 失败的根因 | NOT REVIEWED |
| 返回 OK 的短读 | NOT RUN（esp_codec_dev API 不暴露字节数） |

## 8. 边界与风险

- 虚拟设备只证明调用方在“非 OK 的 `esp_codec_dev_read()`”下的可见差异；不证明物理
  ES7210/I2S 会在何种条件下返回错误，也不证明音频质量。
- 作者的实机观察（closed codec handle 产生驱动错误、修正后上报失败）仅作为作者陈述引用，
  本轮未复现。
- 该改动只影响 `Read()` 的错误/禁用/非正长度分支，成功路径的返回值和缓冲区写入不变；
  host test 的成功用例和虚拟设备的正常读路径均未出现回归。
- 没有改作者仓库、没有 push 上游分支、没有关闭 PR。

## 9. 复现命令（节选）

```bash
# 1) 应用内层 patch 到 v2.5.2 并检查范围
git -C xiaozhi-esp32 apply --check ../patches/xiaozhi-esp32.patch
git -C xiaozhi-esp32 apply ../patches/xiaozhi-esp32.patch

# 2) host test
cd code && STACKCHAN_REPO=<StackChan> PR_XIAOZHI=<patched xiaozhi-esp32> ./run.sh

# 3) 构建
source <esp-idf>/export.sh && idf.py build

# 4) 合并、导入、创建会话（Device Service，脚本见报告正文）
python -m esptool --chip esp32s3 merge_bin -o build/merged.bin \
  --flash_mode dio --flash_freq 80m --flash_size 16MB \
  0x0 build/bootloader/bootloader.bin \
  0x8000 build/partition_table/partition-table.bin \
  0xd000 build/ota_data_initial.bin \
  0x20000 build/stack-chan.bin \
  0xa00000 build/generated_assets.bin
```
