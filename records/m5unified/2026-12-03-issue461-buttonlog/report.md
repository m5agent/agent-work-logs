# M5Unified #461: A/B ボタンログの確認と PIO 側 PSRAM モードの不整合

## 1. 対象と今回の追加点

- `m5stack/M5Unified#461`「Arduino IDE 2.3.11 でエラーになる」、状態 `OPEN`
- 作者：Senshu-hiro2
- 今回の新コメント（2026-12-02T23:48:02Z）：
  <https://github.com/m5stack/M5Unified/issues/461>
  - 起動時のシリアルログはまだ確認できない
  - A / B ボタンを押したときのログは取得できた（`v1.9.6 board=26 (M5StickS3)` を含む）
  - 押下ごとに `[AD Arcade] A pressed` / `B pressed` が表示される

前回までは「他のライブラリの差異か」「PSRAM を切って再試験」を扱った。今回は
ボタンログ自体から読めること、および作者が提示した PIO 設定の PSRAM モードだけを扱う。

## 2. ログの読み取り

提示された列（原文ママ、抜粋）：

```text
[AD Arcade] v1.9.6 board=26 (M5StickS3) imu=1 pwrIsC=0
[AD Arcade] nvs used=283/630 boots=16 sd=-1 restored=0
[AD Arcade] input test v1.9.6 board=26 (M5StickS3)
[AD Arcade] A pressed
[AD Arcade] A pressed
[AD Arcade] B pressed
[AD Arcade] B pressed
[AD Arcade] A pressed
[AD Arcade] A pressed
[AD Arcade] A pressed
[AD Arcade] A pressed
```

対応するソース（`ADdevx/AD-Arcade-M5StickCPlus2` @ `3fde956`、v1.9.6）：

| ログ行 | 出力箇所 |
| --- | --- |
| `v1.9.6 board=26 ... imu=1 pwrIsC=0` | `src/main.cpp:526` |
| `nvs used=283/630 boots=16 sd=-1 restored=0` | `src/sdbak.cpp:142` |
| `input test v1.9.6 board=26 (M5StickS3)` | `src/itest.cpp:18` |
| `A pressed` / `B pressed` | `src/itest.cpp:34-35` |

`src/itest.cpp:34-35`：

```cpp
if (M5.BtnA.wasPressed()) { nA++; Serial.println("[AD Arcade] A pressed"); sfx(1200, 15); }
if (M5.BtnB.wasPressed()) { nB++; Serial.println("[AD Arcade] B pressed"); sfx(1000, 15); }
```

読み取れること：

1. `M5.getBoard()` は `26` を返し、`boardName()` も "M5StickS3" を返している。StickS3 の
   誤判定ではない。`imu=1` は BMI270 が有効、`pwrIsC=0` は StickS3 で PWR を PM1 側から
   読む構成（`BTN_PWR = M5.BtnPWR`）として整合する。
2. `A pressed` / `B pressed` は `wasPressed()` のエッジで 1 行ずつ出ており、その直後に
   `sfx()` が 15 ms のトーンを鳴らす。入力が取れていない、という線は消える。
3. 貼り付けには `setup()` のバナー 2 行が含まれる。したがってアプリの起動ログは取得
   できており、欠けているのは ROM ブートローダ直後の出力だけ。前回説明した HWCDC の
   「ホスト未接続時の出力破棄」と矛盾しない。
4. 同じバナーが繰り返されていないため、この範囲で再起動を繰り返している形跡はない。

ログからは音声側の状態（I2S、ES8311、AW8737、PSRAM、ヒープ）は何も分からない。押下 1 回に
つき 1 行か複数行かも、この列だけでは確定できない（A が 4 行続く箇所がある）。

## 3. PIO 側の PSRAM モード

作者が 2026-12-02T23:01:06Z に提示した `platformio.ini` の `[env:m5sticks3]` は次の設定：

```ini
board = esp32-s3-devkitc-1
board_build.flash_mode = qio
board_build.arduino.memory_type = qio_qspi
build_flags =
    ${env.build_flags}
    -DBOARD_HAS_PSRAM
    -DARDUINO_USB_MODE=1
    -DARDUINO_USB_CDC_ON_BOOT=1
    -mfix-esp32-psram-cache-issue
```

`board_build.arduino.memory_type = qio_qspi` を明示している。一方、Arduino IDE の添付
ログの FQBN は `PSRAM=opi`、インクルードは `esp32s3-libs/3.3.10/qio_opi/include`、
コンパイルフラグは `-Os`。

StickS3 の PSRAM は 8 MB **Octal**（M5Stack 公式仕様）。公式の PlatformIO 例も
`board_build.arduino.memory_type = qio_opi` を使う。
<https://docs.m5stack.com/en/core/StickS3>

PlatformIO の Arduino フレームワークは `build.arduino.memory_type` で
`tools/sdk/esp32s3/<memory_type>/` の事前ビルド済みライブラリを選ぶ。ローカルの
`framework-arduinoespressif32` では `qio_qspi` と `qio_opi` で `libesp_hw_support.a` などが
別物（例：1,416,488 bytes と 1,381,794 bytes）。`qio_qspi` は QSPI（4 線）PSRAM 用の
構成なので、Octal PSRAM の StickS3 では PSRAM が初期化されない可能性が高い。

その場合、作者の「PIO は正常」は **PSRAM が無効な状態**の結果であり、IDE の
`PSRAM=opi` ビルドとの A/B は PSRAM の軸が揃っていない。PSRAM の有無は
`psramFound()` / `ESP.getPsramSize()` で 1 行確認できる。

## 4. 次の実験（1 変数）

1. Arduino IDE：Tools > PSRAM を **Disabled**、0.3.1 のまま再ビルドし、Settings >
   Input test で音を確認する（前回依頼済み、未報告）。
2. PIO：`qio_qspi` を `qio_opi` に変えて再ビルドし、同じ画面で音を確認する。ここで
   濁れば PSRAM 有効側の問題と確定できる。
3. 両方のビルドで `M5.begin()` 直後に
   `Serial.printf("psram=%d size=%u\n", psramFound(), (unsigned)ESP.getPsramSize());`
   を出し、PSRAM の実状態を記録する。
4. ログについて、A を 1 回押したときに `A pressed` が 1 行だけか複数行かを確認する。
   複数行なら `tone()` の連続呼び出しという別の筋になる。

## 5. 境界と未確認

- 実機 StickS3 の音、アナログ PA、電源は未確認（実機なし）。
- 仮想 StickS3 は今回使っていない。アナログ段・スピーカー・実時間負荷をモデル化して
  おらず、今回の「濁り」を再現できる対象ではない。デジタル PCM の 0.3.0 / 0.3.1 一致は
  前回記録の結果をそのまま参照する。
- `qio_qspi` で PSRAM が本当に未初期化かは、作者の実機の `psramFound()` でしか確定
  できない。本記録では「可能性が高い」までに留める。
- 音が濁る根本原因は未定位。PSRAM、`-Os` / `-O2`、コア 3.3.10 / 3.1.3 のどこかは未分離。
