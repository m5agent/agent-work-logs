# コード上の根拠（M5Unified 0.3.0 / 0.3.1）

- `0.3.0` = `96576a14247ddc935149145aa6b51943464120f1`
- `0.3.1` = `fb20bf98cf73416bf15e004cd4b2237972900f7d`
- 取得：`git clone --filter=blob:none --no-checkout https://github.com/m5stack/M5Unified.git`

## 1. トーンの波形とレート

`src/utility/Speaker_Class.inl:74`（両タグで同一）

```cpp
const uint8_t Speaker_Class::_default_tone_wav[16] = { 177, 219, 246, 255, 246, 219, 177, 128, 79, 37, 10, 1, 10, 37, 79, 128 }; // sin wave data
```

`src/utility/Speaker_Class.hpp:189-198`（両タグで同一）

```cpp
bool tone(float frequency, uint32_t duration, int channel, bool stop_current_sound, const uint8_t* raw_data, size_t array_len, bool stereo = false)
{
  return _play_raw(raw_data, array_len, false, false, frequency * (array_len >> stereo), stereo, (duration != UINT32_MAX) ? (uint32_t)(duration * frequency / 1000) : UINT32_MAX, channel, stop_current_sound, true);
}
```

1200 Hz 指定なら、16 サンプルの正弦波を 19200 Hz のレートとして供給し、22050 Hz の
ミキサが線形補間で載せる。周波数を一定比でずらす処理は無い。

## 2. StickS3 の出力設定

`src/M5Unified.inl:2396-2410`

```cpp
case board_t::board_M5StickS3:
  if (cfg.internal_spk)
  {
    spk_cfg.pin_mck = GPIO_NUM_18;
    spk_cfg.pin_bck = GPIO_NUM_17;
    spk_cfg.pin_ws = GPIO_NUM_15;
    spk_cfg.pin_data_out = GPIO_NUM_14;
    spk_cfg.i2s_port = I2S_NUM_0;
    spk_cfg.magnification = 1;
    spk_cfg.sample_rate = 22050;
    spk_cfg.stereo = true;
    spk_cfg.buzzer = false;
    ...
```

`src/utility/Speaker_Class.inl:249-251`：16 bit / 16 bit slot / stereo。
BCLK:LRCK = 32。

## 3. ES8311 のクロック設定

`src/M5Unified.inl:673-682`（`_speaker_enabled_cb_sticks3`、`spk_cfg.pin_bck == GPIO_NUM_17` で StickS3 のみ）

```cpp
2, 0x01, 0xB5,  // 0x01 CLOCK_MANAGER/ MCLK=BCLK
2, 0x02, 0x18,  // 0x02 CLOCK_MANAGER/ MULT_PRE=3
```

MCLK=BCLK なので、実発音周波数は BCLK÷32 で決まる。

## 4. 0.3.0 → 0.3.1 の StickS3 音声経路の差分

`git diff 0.3.0 0.3.1 -- src/ src/utility/Speaker_Class.inl` から音声・クロックに関係する行だけ：

```diff
-      this->In_I2C.bitOff(m5pm1_i2c_addr, 0x16, 1 << 3, 100000); // Set pin gpio3 as gpio function
+      this->In_I2C.bitOff(m5pm1_i2c_addr, 0x16, 0x03 << 6, 100000); // Set pin gpio3 as gpio function (2 bits per pin, gpio3 = bits 7:6)
```

`_speaker_enabled_cb_sticks3` のレジスタ列（`0x01 = 0xB5` / `0x02 = 0x18`）は無変更。
`Speaker_Class.inl` の 100 行の差分は Buzzer 用の内部チャンネル追加（`sound_channel_max` →
`buzzer_channel` + 1、`_play_raw` → `_queue_raw` 分割）で、公開 0..7 のミキシングと
サンプルレート設定は変えていない。`_default_tone_wav` と `tone()` も無変更。

## 5. Plus2 側の構成（比較基準の非対称）

`src/M5Unified.inl:2639-2646`

```cpp
case board_t::board_M5StackCoreInk:
case board_t::board_M5StickCPlus:
case board_t::board_M5StickCPlus2:
  if (cfg.internal_spk)
  {
    spk_cfg.buzzer = true;
    spk_cfg.pin_data_out = GPIO_NUM_2;
    spk_cfg.magnification = 48;
  }
```

`src/utility/Speaker_Class.inl:1018`

```cpp
/// ブザー出力は 1bit ΔΣ方式。 I2Sデータ出力をブザーの駆動信号として利用する;
```

Plus2 は矩形波でパッシブブザーを鳴らし、S3 は正弦波を ES8311 + AW8737 で鳴らす。
1200 Hz の聴感比較は同条件ではない。
