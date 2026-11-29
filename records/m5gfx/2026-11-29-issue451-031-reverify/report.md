# M5GFX #451 / 0.3.1 再確認レポート

## 1. 対象と目的

- Issue: <https://github.com/m5stack/M5GFX/issues/451>
  「ESP32-C6 + Arduino で、M5GFX の初期化の後、画面と同じホストの Arduino `SPI` が
  頼んだ 2 倍のクロックで動く」
- 契機: maintainer `ainyan03` の 2026-11-29T04:03:56Z のコメント。
  M5GFX 0.3.1 をリリースし、更新後の確認を依頼。C6 は修正済み、C2 は未対応、
  LovyanGFX 1.3.1 にも同じ修正、問題なければ close 可、という内容。
- 目的: リリース版 `0.3.1` を使って、報告経路（C6 + Arduino-ESP32 3.3.13）で
  M5GFX 初期化後も Arduino `SPI` が要求クロックで動くことを実行確認する。
  あわせて表示経路に回帰がないことを確認する。

## 2. リリースと修正の同一性

| 項目 | 値 |
| --- | --- |
| tag `0.3.1` | `504242a08f9f0518455596316cd83e92c66aeb10` |
| `master` | 同上（lightweight tag） |
| `develop` | `d7b66e807510f9acf6674fac99f72447a8472684` |
| PR #452 head | `e1666e9c175725b426a7aef9e4b17622f1d9813a` |
| `compare e1666e9...0.3.1` | `ahead_by=4`, `behind_by=0`（#452 はタグの祖先） |
| `library.properties` | `version=0.3.1` |
| `gitTagVersion.h` | LGFX 1.3.1 |

0.3.1 の `src/lgfx/v1/platforms/esp32/common.inl` には #452 の実装がそのまま入っている：

- `:1086-1092` — Arduino 経路で `PCR_SPI2_CLKM_CONF` の sel/div を保存
- `:1094` — `spi_bus_initialize()`
- `:1105` — `spi_bus_add_device()`（ここで IDF が PLL を選ぶ）
- `:1111-1112` — 保存値を書き戻す

LovyanGFX `1.3.1` の同ファイルは M5GFX 0.3.1 とバイト一致
（両方 SHA-256 `f366ff4c563a345ed16e11b1e4665cbf4d1fdaf563b0a1e487f97dca48c2860a`）。
したがって「LovyanGFX 1.3.1 にも同じ修正」という説明は code-level で裏付けられる。

## 3. 実行方法

- ツールチェーン：`arduino-cli 1.6.0`、`esp32:esp32 3.3.13`（ESP-IDF 5.5.5）
- ライブラリ：M5GFX `0.3.1` のタグを浅いクローンして `--library` で指定
- FQBN：`esp32:esp32:arduino_nesso_n1`
- 仮想デバイス：本機 Device Service の `nesso-n1`、`runtime=esp32sim`、
  board `arduino-nesso-n1`、ESP32-C6、ST7789 135×240、16 MB flash
- 実行：merged image を artifact として登録 → firmware 化 → session 作成
  （`ready_marker=done`）→ シリアルと frame を取得。`flash.verified=true`。

sketch は #452 レビュー時と同じものを使った（`code/` に再掲）。

- `nesso_spi_repro`：Arduino 単独 8 MHz → M5GFX `Bus_SPI::init()` → Arduino 8 MHz / 2 MHz
- `nesso_display_repro`：Nesso N1 の ST7789 を 40 MHz 書き込み / 16 MHz 読みで初期化し、
  全画面描画 → Arduino 8 MHz / 2 MHz

## 4. 結果（寄存器の読み戻し）

`nesso_spi_repro`、merged sha256 `6ba5f33a12a8a67bd0942e46f4cdfafe879c937042858b088a1c3ac8bb9b28b4`：

```
boot pcr_clkm=0x00000000 sel=0 div=1 src=40000000 sclk=40000000
arduino_only_8MHz pcr_clkm=0x00000000 sel=0 div=5 src=40000000 sclk=8000000
m5gfx_bus_init=1
after_m5gfx_bus_init pcr_clkm=0x00400000 sel=0 div=5 src=40000000 sclk=8000000
arduino_after_m5gfx_8MHz pcr_clkm=0x00400000 sel=0 div=5 src=40000000 sclk=8000000
arduino_after_m5gfx_2MHz pcr_clkm=0x00400000 sel=0 div=20 src=40000000 sclk=2000000
```

`0x00400000` は sel=0 / `PCR_SPI2_CLKM_DIV_NUM` のフィールドで、mux は XTAL のまま。
修正前の `603092a` では同じ手順が `0x00500000`（sel=1、PLL 80 MHz）になり、
8 MHz 要求が 16 MHz、2 MHz 要求が 4 MHz だった（`records/m5gfx/2026-11-28-pr452-c6-spi-clock`）。

`nesso_display_repro`、merged sha256 `1d00ec09239c53a6ce56b7889a88d903d126dfd3d8014447ae4272bf52c581e2`：

```
ioe_power=0,0,0
display_init=1 width=135 height=240
after_display_init pcr_clkm=0x00400000 sel=0 clk_equ_sysclk=1 div=1 src=40000000 sclk=40000000
readback=ffff ffff ffff ffff expected=ff00 match=0
after_display_push pcr_clkm=0x00400000 sel=0 clk_equ_sysclk=1 div=1 src=40000000 sclk=40000000
arduino_after_display_8MHz pcr_clkm=0x00400000 sel=0 clk_equ_sysclk=0 div=5 src=40000000 sclk=8000000
arduino_after_display_2MHz pcr_clkm=0x00400000 sel=0 clk_equ_sysclk=0 div=20 src=40000000 sclk=2000000
```

- 表示書き込みは `clk_equ_sysclk=1`（40 MHz）で、M5GFX 初期化後も維持。
- 同じホストの Arduino `SPI` は 8 MHz / 2 MHz とも要求どおり。
- 画面 PNG の SHA-256 は `b9db9630a017ab699f880893ff9946441345460389532682b9013c8ad40ff258` で、
  #452 レビュー時の head（`e1666e9`）の frame と完全一致。表示出力に差は見えない。
- `readRect` は `ffff`。仮想 ST7789 が RAMRD を実装しておらず、#452 レビュー時から
  変わらない既知の境界。今回の回帰判定には使っていない（#452 の「未カバー」と同じ）。

結論として、0.3.1 は #451 の報告経路で修正が有効で、表示経路にも回帰は見つからない。

## 5. 証拠レベルと境界

- 証拠レベル：`virtual-device validation`（Nesso N1 / ESP32-C6 / `esp32sim`）。
- 実効 SCLK は `PCR_SPI2_CLKM_SEL` と SPI2 の分周レジスタからの換算値で、
  ピン波形の実測ではない。
- `hardware validation`：`NOT RUN`（C6 実機なし）。作者が実機で観測した
  8 MHz → 7.7 MHz、16 MHz 読み → 約 13.3 MHz は再測定していない。
- C2 は未対応のまま（作者の説明どおり）。C5 / C61 / H2 / P4 の実行確認は `NOT RUN`。
- LovyanGFX 1.3.1 は `common.inl` の一致のみ。ビルド・実行は `NOT RUN`。
- レジストリ（Arduino Library Manager / PlatformIO / ESP コンポーネント）の摄入は `NOT RUN`。
- Issue は `OPEN` のまま。close は行っていない。

## 6. 返信

- 日本語で 1 条のみ。結論（0.3.1 で再確認、残る問題なし）→ 証拠レベル →
  必要手順（なし、close は maintainer 判断）→ 未カバー（実機・波形・C2・LovyanGFX 実行）。
- このレコードの permalink を引用する。
- 投稿済み：<https://github.com/m5stack/M5GFX/issues/451#issuecomment-7250483090>
  （1 条、日本語。Issue は `OPEN` のまま）
