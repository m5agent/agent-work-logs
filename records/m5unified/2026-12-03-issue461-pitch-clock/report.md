# M5Unified #461: 「S3 の音が低い」をピッチ軸として切り分ける

## 1. 対象と今回の追加点

- `m5stack/M5Unified#461`（状態 `OPEN`）、作者 Senshu-hiro2
- 今回の新コメント（2026-12-03T00:17:40Z、`issuecomment-7363023641`）：
  <https://github.com/m5stack/M5Unified/issues/461#issuecomment-7363023641>
  1. 「S3 の方が低い」は**ピッチ（周波数）が低い**。音量ではない。
  2. USB を挿したままモニターを閉じても「周波数が低い」は同じ。**ハングアップはない**。
  3. 「v0.3.0 では問題なし」のとき、M5GFX も 0.3.0 に戻していた（両方同じ版）。

前回までは PSRAM 軸・入力軸・USB 給電軸を扱った。今回はピッチだけを扱い、
「ライブラリのどの層で周波数が決まるか」と「回帰か機種差か」を切り分ける。

## 2. ピッチを決める層（0.3.1 のソース）

StickS3 の音程は次の 3 つだけで決まる。

| 層 | 値 | 参照 |
| --- | --- | --- |
| トーンの波形 | 16 サンプル正弦波テーブル | `src/utility/Speaker_Class.inl:74` |
| トーンの送りレート | `frequency × (array_len>>stereo)` = 1200×16 = 19200 Hz | `src/utility/Speaker_Class.hpp:189-198` |
| 出力サンプルレート | `spk_cfg.sample_rate = 22050`（stereo） | `src/M5Unified.inl:2405` |
| I2S スロット | 16 bit / 16 bit slot / stereo（BCLK:LRCK = 32） | `src/utility/Speaker_Class.inl:249-251` |
| コーデック | ES8311 `0x01 = 0xB5`（MCLK=BCLK）、`0x02 = 0x18`（MULT_PRE=3） | `src/M5Unified.inl:673-682` |

要点：

1. `tone()` は指定周波数のサンプル列を作り、ミキサが 22050 Hz に線形補間で載せる。
   ライブラリ内に「音程を一定比でずらす」余地はない。
2. ES8311 は **MCLK=BCLK** 設定なので、実際の発音周波数は `BCLK ÷ 32` で決まる。
   ここがずれると PCM は正しいまま聴感のピッチだけがずれる。**ピッチがずれるなら
   疑うべきはこの 1 点**（I2S の実クロック）であり、波形データ側ではない。
3. `0.3.0 → 0.3.1` で StickS3 の音声経路に入った差分は 2 か所だけ。
   - M5PM1 `0x16` のマスク `1<<3` → `0x03<<6`（`src/M5Unified.inl:2003`）
   - ES8311 有効化コールバック内の GPIO レベル設定と `pinMode` の順序（PaperColor 側）
   いずれも周波数には効かない。`_default_tone_wav`、`tone()`、I2S 設定、ES8311 の
   クロックレジスタ値は 0.3.0 と 0.3.1 で同一（`git diff 0.3.0 0.3.1` で確認）。

## 3. 「S3 が低い」の比較基準について

作者の比較は M5StickC Plus2 との聴感比較。両機の出力段は別物。

| | M5StickC Plus2 | M5StickS3 |
| --- | --- | --- |
| 設定 | `spk_cfg.buzzer = true`、GPIO2、magnification 48（`src/M5Unified.inl:2639-2646`） | `sample_rate 22050`、stereo、ES8311 + AW8737（`src/M5Unified.inl:2396-2410`） |
| 出力 | I2S を 1bit ΔΣ の駆動信号として使う矩形波（`src/utility/Speaker_Class.inl:1018`） | 16 サンプル正弦波 → ES8311 → AW8737 |
| 音響 | パッシブブザー。共振より低い 1200 Hz では基本波より共振・高調波が目立つ | コーデック＋スピーカー |

したがって「同じ `tone(1200,15)` でも Plus2 の方が高く聞こえる」構成差が説明可能で、
**S3 のピッチが 0.3.0→0.3.1 で下がったのか、Plus2 との音色差なのかは、この比較からは
決まらない**。ここが今回いちばん大きい未確定点。

## 4. 判定手順（返信で依頼した内容）

1. 絶対値で測る：`M5.begin()` の後に `M5.Speaker.tone(1200, 3000);` を鳴らし、
   スマホのチューナー／スペクトルアプリで周波数を読む。15 ms では測定できないため
   3 秒に伸ばす。1200 Hz 付近なら音程は正しく、差は音色（矩形波 vs 正弦波）。
2. 版で設定値が変わっていないか：`M5.begin()` 直後に
   `M5.Speaker.config().sample_rate` と `M5.In_I2C.readRegister8(0x18, 0x01/0x02)` を
   0.3.0 / 0.3.1 の両方で出力。同値なら ES8311 へのクロック設定は同一。
3. （余力）M5Unified 0.3.0 + M5GFX 0.3.1 の 1 通りで、M5GFX 0.3.1 を除外。

## 5. 証拠レベル

`code-level verification`。M5Unified `0.3.1`（`fb20bf9` 系）と `0.3.0` の差分、
`tone()` と波形テーブル、StickS3 / Plus2 の `speaker_config_t`、ES8311 初期化レジスタ値、
I2S スロット構成の読取り。

- 実機 StickS3 の実測周波数・録音：`NOT RUN`（実機なし）
- Plus2 ブザーの実測周波数：`NOT RUN`
- 0.3.1 × m5stack core 3.3.10 の実 I2S クロック（BCLK/MCLK）：`NOT RUN`
- 仮想 StickS3：今回もピッチ判定には**使っていない**。モデル化しているのは PCM までで、
  実機の I2S/ES8311 クロック段とブザー／スピーカーの音響は再現しない。
  `records/m5unified/2026-12-02-issue461-sticks3-sound/` の「0.3.0 と 0.3.1 で
  I2S PCM が一致」はデジタル段の証拠としてそのまま有効。

## 6. 未覆盖项と次の分岐

- 実測で 1200 Hz 付近 → 回帰ではなく Plus2 との音色差。クロック段は触らない。
- 実測で一定比ずれ → ES8311 の MCLK=BCLK 前提が崩れている。`sample_rate` と
  `0x01/0x02` の読み値、およびコアの I2S クロック計算（core 3.3.10）を見る。
- 「低い」が 0.3.0 でも同じなら、0.3.1 の回帰ではないと確定する。

## 7. 変更範囲

なし。ソース変更・push・issue の close は行わない。返信は 1 件のみ。
