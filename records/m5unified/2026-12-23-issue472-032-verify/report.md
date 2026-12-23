# M5Unified #472 CoreP4X 画面内タッチボタン 0.3.2 再確認報告

## 背景

- 来源：[m5stack/M5Unified#472](https://github.com/m5stack/M5Unified/issues/472)（日文、`OPEN`）。
- 2026-12-21 に m5agent が CoreP4X の画面内タッチボタン欠落を確認し、ローカル補丁を
  仮想 CoreP4X で検証した（`records/m5unified/2026-12-21-issue472-corep4x-touch-buttons/`）。
- 2026-12-22 に ainyan03 が `#475` の `develop` 取り込みと実機 CoreP4X での確認を報告。
- 2026-12-23 の新コメント：`M5Unified 0.3.2` / `M5GFX 0.3.2` をリリースしたので、
  ライブラリを更新して CoreP4X の画面内タッチボタン動作を確認し、問題なければ Issue を
  クローズしてほしい。
- 目标：公開リリース 0.3.2 のソースとビルド済みイメージで、CoreP4X の
  `BtnA` / `BtnB` / `BtnC` と `setTouchButtonHeightByRatio()` が実際に動くことを再検証する。

## 結論

- 状態：`PASS`（virtual-device validation + code-level verification）；実機 `NOT RUN`。
- `M5Unified 0.3.2` に前回依頼した `#475` の変更が含まれ、公開リリースのビルドで
  仮想 CoreP4X の画面内タッチボタンが期待どおり動作した。
- Issue は `OPEN` のまま。当方は外部 Issue をクローズしないため、返信では確認結果を伝え、
  クローズ判断を先方に委ねる。

## 證據

### ソース確認（M5Unified 0.3.2 `9aac9ffe...`）

- `src/M5Unified.inl:3065-3069`：`update()` のタッチボタン `switch` に
  `case board_t::board_M5CoreP4X: tb_w = 480; tb_y = 480; tb_k = 409; // (65536*3/480)`。
- `src/M5Unified.inl:3453-3455`：`setTouchButtonHeightByRatio()` に
  `case board_t::board_M5CoreP4X: height = 480;`。
- 参考：同じ `switch` の Tab5 行は `tb_k = 273; // (65536*3/720)` に修正済み。

### ビルド

- 工具链：arduino-cli 1.6.0、`m5stack:esp32@3.3.10-a`。
- ライブラリ：M5Unified 0.3.2 と M5GFX 0.3.2 の公開タグを浅クローンして使用。
- FQBN：`m5stack:esp32:m5stack_corep4x`。
- 探针：`code/touchbtn.ino`。`M5.begin()` 後に BOARD / DISP / TOUCH を出力し、
  `setTouchButtonHeightByRatio(64)` の後に `getTouchButtonHeight()` と `READY` を出力。
  `loop()` で `M5.update()` を回し、`BtnA/B/C` の変化と `Touch` の raw / disp 座標を出力。
- 成果物：16 MiB merged image、SHA-256
  `4c26533732164b71065da4c2c9bf1ba4a1185f404f69a1266c5882277e70de85`。

### 仮想デバイス実行

- Device Service の `corep4x` プロフィール（`runtime=esp32sim`、16 MiB Flash /
  32 MiB PSRAM、480x480 ST7102 + CST3530）に merged image を投入。
- session `9ceaff51be7c4319b0e379fc169b35b3`、runtime commit
  `3266dad3a5a506ff530ff2752d913a9bff5560ca`。
- 起動シリアル：`BOARD 31`、`DISP 480 x 480`、`TOUCH 1`、`BTNH 120`、`READY`。
- タッチ注入（display coordinate、down → 0.3 s → serial → up → 0.3 s → serial）：

| 注入点 | 押下時シリアル | 離した時シリアル |
| --- | --- | --- |
| 上部 `(240, 40)` | `TP n=1 raw=(240,40) disp=(240,40)` | `TP n=0` |
| 中央 `(240, 240)` | `TP n=1 raw=(240,240) disp=(240,240)` | `TP n=0` |
| 下部左 `(80, 400)` | `BTN A=1 B=0 C=0`, `TP n=1 raw=(80,400) disp=(79,400)` | `BTN A=0 B=0 C=0`, `TP n=0` |
| 下部中央 `(240, 400)` | `BTN A=0 B=1 C=0`, `TP n=1 raw=(240,400) disp=(239,400)` | `BTN A=0 B=0 C=0`, `TP n=0` |
| 下部右 `(400, 400)` | `BTN A=0 B=0 C=1`, `TP n=1 raw=(400,400) disp=(400,400)` | `BTN A=0 B=0 C=0`, `TP n=0` |

## 検証結果

| 層級 | 状態 | 根拠 |
| --- | --- | --- |
| code-level | PASS | 0.3.2 に `board_M5CoreP4X` の `update()` と `setTouchButtonHeightByRatio()` が存在 |
| build | PASS | 公開タグ 0.3.2 で `m5stack_corep4x` 向け 16 MiB merged image をビルド |
| flash / boot | PASS | 仮想 CoreP4X 起動、`BOARD 31` / `DISP 480 x 480` / `TOUCH 1` / `READY` |
| data_behavior | PASS | `BTNH 120`、上部/中央は非反応、下部は A/B/C 押下と離し復帰、raw 座標方向一致 |
| virtual-device | PASS | esp32sim corep4x 実測、`evidence/touch-results.json` |
| hardware | NOT RUN | 実機 CoreP4X は未使用。実機での方向・境界は ainyan03 の確認結果に依拠 |

## 検証境界

- 仮想 CoreP4X の CST3530 タッチモデルへの表示座標注入による確認であり、
  実機パネル装配方向や指接触の物理境界は未計測。
- `setTouchButtonHeight()` の数値直接指定は今回未実行。`setTouchButtonHeightByRatio(64)` と
  同じ内部 `_touch_button_height` / `update()` 経路の確認のみ。
- 仮想セッションは証拠取得後に停止済み。リリースタグのソース、生成物、上流操作以外は変更なし。
