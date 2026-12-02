# PSRAM モードの確認

## 1. Arduino IDE（作者のビルドログ、公開添付）

添付：<https://github.com/user-attachments/files/35770002/Arduino-IDE-log.txt>
（取得日 2026-12-03、268,623 bytes）

ログ先頭の FQBN とコンパイル行：

```text
FQBN: m5stack:esp32:m5stack_sticks3
PSRAM=opi
-DBOARD_HAS_PSRAM
... -IC:\...\packages\m5stack\tools\esp32s3-libs\3.3.10/qio_opi/include ...
-Os
xtensa-esp32s3-elf-g++ 14.2.0（esp-x32 2601）
```

→ IDE 側は 8 線（OPI）PSRAM 有効、`-Os`、m5stack コア 3.3.10。

## 2. PlatformIO（作者が 2026-12-02T23:01:06Z に提示した設定）

```ini
[env:m5sticks3]
platform = https://github.com/pioarduino/platform-espressif32/releases/download/53.03.13/platform-espressif32.zip
board = esp32-s3-devkitc-1
board_build.partitions = default_8MB.csv
board_upload.flash_size = 8MB
board_build.flash_mode = qio
board_build.arduino.memory_type = qio_qspi
build_flags =
    ${env.build_flags}
    -DBOARD_HAS_PSRAM
    -DARDUINO_USB_MODE=1
    -DARDUINO_USB_CDC_ON_BOOT=1
    -mfix-esp32-psram-cache-issue
```

`[env]` に `-O2`。framework 3.1.3 / toolchain 13.2.0（PIO ログ）。

→ PIO 側は QSPI（4 線）PSRAM 設定、`-O2`、framework 3.1.3。

## 3. 公式情報

M5Stack StickS3 の仕様（<https://docs.m5stack.com/en/core/StickS3>）：

- SoC：`ESP32-S3-PICO-1-N8R8`
- PSRAM：`8MB Octal`
- PlatformIO 例：`board_build.arduino.memory_type = qio_opi`

## 4. memory_type が何を選ぶか（ローカル確認）

`~/.platformio/packages/framework-arduinoespressif32/tools/platformio-build-esp32s3.py` は
`build.arduino.memory_type` で `tools/sdk/esp32s3/<memory_type>/` の include とライブラリを
選ぶ。

同一フレームワーク内の variant：

| variant | libesp_hw_support.a |
| --- | --- |
| `qio_qspi` | 1,416,488 bytes |
| `qio_opi` | 1,381,794 bytes |

PSRAM 初期化を含む `libesp_hw_support.a` が別物なので、`qio_qspi` のままだと 4 線モードの
初期化コードが使われる。StickS3 の Octal PSRAM では初期化に失敗し、`psramFound()` が
false のまま起動する可能性が高い（確定には実機の `psramFound()` が必要）。

## 5. 含意

- 作者の「PIO は正常」は、PSRAM が無効な状態の結果である可能性が高い。
- IDE（`PSRAM=opi`）と PIO（`qio_qspi`）の比較は、PSRAM の軸が揃っていない。
- 1 行で確認できる：
  `Serial.printf("psram=%d size=%u\n", psramFound(), (unsigned)ESP.getPsramSize());`
