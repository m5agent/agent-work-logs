# M5Unified #461 M5StickS3 声音异常复查报告

## 1. 条目与现象

- 仓库/编号：`m5stack/M5Unified#461`，标题「Arduino IDE 2.3.11 でエラーになる」，状态 `OPEN`
- 作者：Senshu-hiro2
- 新增评论：2026-12-02T14:02:32Z，
  <https://github.com/m5stack/M5Unified/issues/461#issuecomment-7347884595>
- 现象（作者原文要点）：更新到 v0.3.1 后，M5StickS3 的声音「濁り、ハングアップと間違える
  ような動作」，回到 v0.3.0 即恢复。代码形如：

  ```cpp
  void sfx(int freq, int ms, bool stopPrev) {
    if (g_sound) {
      bgm::onSfx(ms);
      M5.Speaker.tone(freq, ms, -1, stopPrev);
    }
  }
  ```

- 与上一条评论的关系：上一条是 0.3.1 的链接失败，作者已通过删库重装解决；本条是**另一个
  新问题**（M5StickS3 运行期音频），需要单独回答。

## 2. 先看 0.3.0 → 0.3.1 的源码差异

`M5Unified` 0.3.0 (`96576a14…`) 到 0.3.1 (`fb20bf98…`) 的完整 diff 中，M5StickS3 的音频/PA
相关改动只有 `src/M5Unified.inl` 的 PA 控制引脚初始化：

```cpp
// 0.3.0 (src/M5Unified.inl:1979)
this->In_I2C.bitOff(m5pm1_i2c_addr, 0x16, 1 << 3, 100000); // Set pin gpio3 as gpio function

// 0.3.1 (src/M5Unified.inl:2003)
this->In_I2C.bitOff(m5pm1_i2c_addr, 0x16, 0x03 << 6, 100000); // gpio3 = bits 7:6
```

M5PM1 的 `gpio_function_t` 是每引脚 2 bit（`gpio=0b00 / irq=0b01 / special=0b11`），gpio3 位于
`0x16` 的 bit 7:6。0.3.0 清的是 gpio1 字段里的 bit 3（0x08），0.3.1 才对 gpio3 的两位写
0xC0。也就是说：

- 若 `0x16` 的 gpio3 字段本来已是 `0`，两次写入的结果一样，PA 仍由 `0x11` 的 bit 3 控制；
- 只有当该字段在 ESP32 复位后仍被 M5PM1 保留为非 0 时，0.3.0 与 0.3.1 才会出现差异。

其余 `Speaker_Class` 的 0.3.1 改动是给 `M5.Buzzer` 增加第 9 个内部通道，并对
`isPlaying()` / `getPlayingChannels()` / `stop()` 用 0..7 的掩码；`tone()` / `playRaw()` /
混音器对公开通道 0..7 的计算没有改变。

`M5.begin()` 只在 `Speaker_Class::_begin_raw()` 里调用一次 enable 回调（置 `0x11` bit 3），
`Speaker.end()` 时才关闭；不是每次 `tone()` 都开关 PA。

## 3. 虚拟设备复查

### 3.1 方法

在 esp32sim 的 StickS3 虚拟设备上运行同一份最小 probe（见
`evidence/probe-sfx.ino`）：

1. `M5.begin()`，确认 `M5.getBoard() == 26`（StickS3）、Speaker 使能、采样率 22050 Hz；
2. 播放 1 秒 880 Hz 单音；
3. 再用与作者相同的调用形 `tone(freq, 60, -1, true)` 连续播 40 次短 SFX，每次间隔约 40 ms；
4. 通过 Device Service 的 `speaker_capture=true` 抓取 I2S 输出 PCM，并读取 M5PM1 的
   `pa-enabled` 与寄存器。

构建三组固件，板卡都是 StickS3（运行时 `PROBE_BOARD=26`）：

| 变体 | M5Unified | M5GFX | merged SHA-256（前 16 位） |
| --- | --- | --- | --- |
| A | 0.3.0 | 0.3.0 | `b0a92d14…` |
| B | 0.3.1 | 0.3.1 | `56d27433…` |
| C | 0.3.0 | 0.3.1 | `9f3a989e…` |

固件用 `esp32:esp32:esp32s3`（FlashSize=8M、PSRAM=enabled、PartitionScheme=default）构建，
`-DM5GFX_BOARD=26` 作为板型提示；运行期由 M5GFX 识别为 board 26。虚拟设备侧
`device_id=sticks3`、`runtime=esp32sim`，8 MiB Flash / 8 MiB PSRAM。

### 3.2 结果

- 三组 PCM 的公共前缀 **280,972 bytes（22,050 Hz 单声道 s16le，约 6.37 秒，覆盖单音、
  间隔和 40 次 SFX）逐字节完全一致**，公共前缀 SHA-256：
  `c932368827c36a86b3f4a60ff9555b647627bdedb4574acd84ad88a382a67568`。
- 延长采集后，0.3.0 与 0.3.1 的前 **524,288 bytes（约 11.9 秒）也完全一致**，SHA-256：
  `4dd51c0c84c9bad96d1f2c4145b4651179fc7b3cb41fb711e86988a769e58d51`。
- 三组的 metrics 相同：dominant 880.064 Hz、peak 4001、RMS 2305.656。
- 三组运行后的 M5PM1 状态相同：`pa-enabled=true`、`0x11=0x0C`（bit 3 置位）、`0x16=0x00`
  （gpio3 功能位为 0），寄存器前 24 字节一致。

因此，在虚拟 StickS3 上，0.3.0 与 0.3.1（以及 0.3.0 + M5GFX 0.3.1 的混合组合）没有可观测的
数字音频差异；0.3.1 的 Buzzer 内部通道与 PM1 写入在本次路径上没有改变输出。

## 4. 结论与证据等级

**结论：虚拟设备上未能复现 0.3.1 的 M5StickS3 音质/卡死差异；对作者给出的 `tone()` 调用形，
0.3.0 与 0.3.1 的 I2S PCM 与 M5PM1 PA 状态逐字节相同。** 现有证据不能把该症状归因于
0.3.1 的 tone 生成或公开通道混音路径。

**证据等级：`virtual-device validation`**（esp32sim StickS3，M5Unified/M5GFX 0.3.0 与 0.3.1，
同一 probe，PCM + M5PM1 状态对比）。源码差异部分为 `code-level verification`。

**未覆盖/限制**

- 实机 M5StickS3 的声音、模拟功放（PA）、扬声器、电源/电池压降：`NOT RUN`；
  虚拟设备只验证数字 I2S 数据与 PM1 寄存器模型，不建模声学、模拟增益或真实电源跌落。
- 作者完整 GAME 应用（`bgm::onSfx()`、定时器/中断、长时间高频 SFX）：`NOT RUN`；
  只复现了 `tone(freq, ms, -1, stopPrev)` 的调用形。
- 作者环境为 `m5stack:esp32@3.3.10` + Arduino IDE 2.3.11（Windows）；本轮为
  `esp32:esp32@3.3.13` + arduino-cli（macOS），库代码相同但核心版本不同。
- 0.3.1 + M5GFX 0.3.0 的混合组合：`NOT RUN`（0.3.1 的 `depends` 要求 M5GFX >= 0.3.1）。
- 复位后 M5PM1 `0x16` 被保留为非 0 的具体硬件状态：`NOT RUN`，只在虚拟模型上观察到 0。

## 5. 回复中向作者索取的关键信息

1. 编译日志中 M5Unified 与 M5GFX 两边的「次のフォルダのライブラリ…」版本行（确认不是
   M5Unified 0.3.1 + M5GFX 0.3.0 的错配）。
2. 最小 sketch（只 `M5.begin()` + `tone(880, 100, -1, true)` + `M5.update()`）是否也复现；
   以及 USB 供电与电池供电是否有差异。
3. 症状出现时是否伴随复位/欠压（brownout），提供串口日志。
4. 冷启动（完全断电再上电）与 ESP32 软复位后是否都复现——这是唯一与 0.3.1 PM1 改动相关的
   硬件状态差异。
5. 可选隔离：保持 M5GFX 0.3.1，只把 M5Unified 换回 0.3.0（0.3.0 声明 `depends=M5GFX (>=0.3.0)`，
   组合有效），看症状跟哪个库走。

## 6. 产物

- `evidence/probe-sfx.ino`：probe 源码
- `evidence/builds.txt`：工具链、库 commit、构建命令、产物 SHA-256
- `evidence/source-diff.txt`：0.3.0→0.3.1 的 StickS3 音频相关 diff
- `evidence/pcm-compare.txt` / `pcm-compare.py`：PCM 前缀对比与 metrics/PM1 摘要
- `evidence/summary-030.json`、`summary-031.json`、`summary-030g031.json`：三组运行摘要
- `evidence/serial-031.log`：0.3.1 probe 串口标记
- `evidence/issue-thread.md`：条目时间线与最新评论原文

## 7. 发布回复

- 2026-12-02T14:21:48Z 在 `m5stack/M5Unified#461` 发布 1 条日语回复：
  <https://github.com/m5stack/M5Unified/issues/461#issuecomment-7348418396>
- 回复中引用公开记录 commit `b60d999b` 的 `report.md`；未关闭 Issue、未 push 上游、未改他人仓库。
- 回复原文归档于 `evidence/reply.md`。
