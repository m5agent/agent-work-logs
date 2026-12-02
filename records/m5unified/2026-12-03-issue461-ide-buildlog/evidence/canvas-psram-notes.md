# canvas の PSRAM 確保経路（ソース参照）

対象：`ADdevx/AD-Arcade-M5StickCPlus2`（公開、v1.9.6 / HEAD `3fde956`）と
M5GFX 0.3.1（`504242a08f9f0518455596316cd83e92c66aeb10`）。

1. スケッチは `src/main.cpp:12` で
   `M5Canvas canvas(&M5.Display);` を作る。
2. `M5Canvas(LovyanGFX* parent)` は `_psram = true` を設定する
   （M5GFX `src/M5GFX.h:319`:
   `M5Canvas(LovyanGFX* parent) : LGFX_Sprite(parent) { _psram = true; }`）。
3. `src/main.cpp:545` の `canvas.createSprite(SCR_W, SCR_H)` は 240 × 135 × 16 bpp =
   64,800 bytes を確保する。`LGFX_Sprite::createSprite` は `_psram` を
   `Panel_Sprite::createSprite` に渡す（`src/lgfx/v1/LGFX_Sprite.hpp:174`）。
4. `SpriteBuffer::reset` は `AllocationSource::Psram` のとき `heap_alloc_psram` を使い、
   失敗すると `AllocationSource::Dma`（内部 RAM）へフォールバックする
   （`src/lgfx/v1/misc/SpriteBuffer.inl:133-138`）。

結果：

- PSRAM 有効の Arduino IDE ビルド：canvas は PSRAM。
- PSRAM なしの PIO ビルド：canvas は内部 RAM。

作者スクリーンショットの「PSRAM 8124.1/8192.0 kB free」は約 68 kB 使用に相当し、
64,800 bytes の canvas と整合する。

Input test は `src/itest.cpp:90` で毎ループ `present(0, 0); delay(10);` を実行し、
`present()`（`src/main.cpp:69`）が全画面を `pushSprite` する。canvas の置き場所が
フレーム毎のコピー経路に直接効くため、IDE ビルドだけの変数として最初に切り分ける価値がある。

注意：これは「PSRAM 上の canvas が音質を悪化させる」ことの証明ではない。0.3.1 の音声
コード差はビルド非依存なので、実機で PSRAM を切ったときに症状が変わるかどうかを
確認するための仮説として記録する。
