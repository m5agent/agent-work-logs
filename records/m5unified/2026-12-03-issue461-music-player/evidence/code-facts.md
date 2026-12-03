# 該当行の確認

## 公開アプリ（`ADdevx/AD-Arcade-M5StickCPlus2` `3fde956` / v1.9.6）

- `src/music.cpp:303`
  `sfx((int)notes[i].freq, notes[i].dur * 9 / 10 > 30 ? notes[i].dur * 9 / 10 : 30, true);`
  → Music Player のノート再生は `sfx()` 経由。
- `src/main.cpp:232`
  `void sfx(int freq, int ms, bool stopPrev) { if (g_sound) { bgm::onSfx(ms); M5.Speaker.tone(freq, ms, -1, stopPrev); } }`
  → Input test のボタン音と同じ呼び出し形（`tone(freq, ms, -1, true)`）。
- `src/itest.cpp:34-36`
  `if (M5.BtnA.wasPressed()) { nA++; Serial.println("[AD Arcade] A pressed"); sfx(1200, 15); }`
  ほか B（`tone(1000,15)`）、PWR（`tone(800,15)`）。
  → Input test だけが押下ごとに 1 行シリアル出力する。

## M5Unified 0.3.1（StickS3 / Plus2 の音声設定）

- `src/M5Unified.inl:2396-2410`（StickS3）
  `pin_mck=18, pin_bck=17, pin_ws=15, pin_data_out=14, i2s_port=I2S_NUM_0,`
  `magnification=1, sample_rate=22050, stereo=true, buzzer=false, use_dac=false`
- `src/M5Unified.inl:2641-2646`（M5StickC Plus2）
  `spk_cfg.buzzer = true; spk_cfg.pin_data_out = GPIO_NUM_2; spk_cfg.magnification = 48;`

## M5Unified `0.3.0 → 0.3.1` の差分（`src/utility/Speaker_Class.*`）

- Buzzer 用の内部チャンネルを追加：`buzzer_channel = sound_channel_max`
  （=8）、`sound_channel_count = buzzer_channel + 1`、`public_channel_mask = (1u<<8)-1`。
- ミキサのループ上限が `sound_channel_max → sound_channel_count` に変化。
  公開チャンネル 0..7 の処理内容（ゲイン、ミックス、`tone()` の波形）は同一。
- `isPlaying()` / `getPlayingChannels()` / `stop()` が公開チャンネルだけを見るように変更
  （Buzzer を Speaker の公開状態から分離）。
- `_play_raw` は `_queue_raw` に整理。チャンネル未指定時の空きチャンネル選択は従来同等。
- `tone()` の波形テーブル・サンプルレート・ES8311 設定値に変更なし（既報の差分確認と同じ）。

## arduino-esp32 3.1.3（`Serial` = HWCDC）

- `cores/esp32/HardwareSerial.h:354-357`
  `#if ARDUINO_USB_CDC_ON_BOOT` / `#if ARDUINO_USB_MODE` → `#define Serial HWCDCSerial`
- `cores/esp32/HWCDC.cpp:47` `static uint32_t tx_timeout_ms = 100;`
- `cores/esp32/HWCDC.cpp:383` `void HWCDC::setTxTimeoutMs(uint32_t timeout)`
- `cores/esp32/HWCDC.cpp:418-489` `HWCDC::write`：リングバッファ満杯時は
  `xRingbufferSend(..., tx_timeout_ms)` で最大 100 ms 待つ。進捗なしが `tx_timeout_ms` 回
  続くと `connected = false` にして以後は待たない（`log_w("write failed due to waiting USB
  Host - timeout")`）。

## 検索・確認に使ったコマンド

```
gh api repos/m5stack/M5Unified/issues/461/comments --paginate
git clone --filter=blob:none https://github.com/m5stack/M5Unified.git
git diff 0.3.0 0.3.1 -- src/utility/Speaker_Class.hpp src/utility/Speaker_Class.inl
git clone --depth 50 https://github.com/ADdevx/AD-Arcade-M5StickCPlus2.git
grep -rn "tone(\|playRaw\|playWav\|Speaker" src/*.cpp src/*.h
curl -sL https://raw.githubusercontent.com/espressif/arduino-esp32/3.1.3/cores/esp32/HWCDC.cpp
curl -sL https://raw.githubusercontent.com/espressif/arduino-esp32/3.1.3/cores/esp32/HardwareSerial.h
```
