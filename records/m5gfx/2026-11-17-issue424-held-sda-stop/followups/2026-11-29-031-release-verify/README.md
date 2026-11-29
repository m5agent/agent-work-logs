# M5GFX #424 follow-up: 0.3.1 収録確認と仮想デバイス起動

- 日期：`2026-11-29`
- 结果：`PARTIAL`（release 0.3.1 にレビュー済み修正が同一 blob で入ること、host 34/34・`held_sda_release` 44 例、Core2 / StickS3 仮想デバイスの起動と板型判定は PASS。修正経路そのもの（保持 SDA）の hardware / virtual-device validation は `NOT RUN`）
- 工作类型：`issue`
- 问题来源：[m5stack/M5GFX#424](https://github.com/m5stack/M5GFX/issues/424)、作者 `GOB52`、maintainer `ainyan03` の
  2026-11-29T04:03:48Z コメント「#427 を含む 0.3.1 をリリースしたので更新して確認してほしい」
- 対象リリース：M5GFX `0.3.1` = `504242a08f9f0518455596316cd83e92c66aeb10`
  （lightweight tag、tree `2c9537db15b75f0bb6355c4c31b3f9bb79189cf1`、`library.properties` は `version=0.3.1`）
- 比較対象：PR [#427](https://github.com/m5stack/M5GFX/pull/427) merge `ce73a4deb28854d7fc2ba0a2361792355dbd6b9f`、
  reviewed head `fa2bc6957a3f56a4087b7b1de70f1d16b17b266e`
- 环境：macOS arm64、ESP-IDF v6.1（xtensa-esp-elf 15.2.0）、本机 Device Service の 36 profile
  （ESP32-C5 なし。C6 は `nanoc6` / `nesso-n1`、P4 は `tab5`）

## 结论

1. `0.3.1` の `src/board_detect/probe_hardware.inl` は、レビュー済み `fa2bc69` と同一の git blob
   `cb8577113cf72abfaaa7cdaae9ac02b8a46ad9a6`。`0.3.0` は旧実装
   `437cb85547b0f5bf396bc7439b275e840184b066`（= `b48dce0`）のままで、リリースで修正が
   置き換わったことを確認した。追加のコード指摘はない。
2. tag は PR #427 の merge `ce73a4de` を祖先に含み（`0.3.1` まで 56 commits, behind 0）、
   リリースノートにも #427 の項目がある。`0.3.1` の tree は `develop` head `d7b66e8` と同一。
3. host 側は `sh test/board_detect/run.sh` が 34/34、`held_sda_release` 単体が 44 例すべて合格。
4. 0.3.1 のソースを ESP-IDF v6.1 でビルドし、Core2（`esp32sim`）と StickS3（`qemu`）の
   仮想デバイスで起動・板型判定・描画まで PASS。これは「更新後に通常起動が壊れていない」
   ことの確認であり、保持 SDA の STOP ループを行使した結果ではない。
5. 修正経路そのものの runtime 検証は `NOT RUN`。C5 の実機も profile もなく、エミュレートされた
   I2C バスに「リセット直前の転送でスレーブが SDA を保持した状態」を注入する手段がない。
   P4（`tab5`）profile も同じ理由で代替にならない。

## 关键证据

- [tag とソース同一性](evidence/tag-facts.txt)：tag/commit/tree、`library.properties`、#427 merge の系譜、
  `probe_hardware.inl` の blob 比較（0.3.1 / 0.3.0 / `b48dce0` / `fa2bc69`）、リリースノート抜粋
- [host suite 全出力](evidence/host-suite.txt)：34 programs、`held SDA release: 44 cases passed`
- [仮想デバイス起動の要約](evidence/virtual-device.txt)：ビルド条件、harness sha256、artifact / firmware /
  session ID、串口マーカー、frame sha256
- [Core2 串口](evidence/core2-serial.json)：`[Autodetect] M5StackCore2`、`init=1 board=2 width=320 height=240`
- [StickS3 串口](evidence/sticks3-serial.json)：`[Autodetect] board_M5StickS3`、`init=1 board=26 width=135 height=240`
- [Core2 frame](evidence/core2-frame.png) / [StickS3 frame](evidence/sticks3-frame.png)：赤左半・紺右半・白枠と
  `M5GFX 0.3.1 / init=1 / board=N` の描画
- [Device Service profile 一覧](evidence/device-profiles.txt)：36 profile、C5 なし
- [issue 最新状態](evidence/issue-424-state.json)：OPEN、4 comments、最新は `ainyan03` 2026-11-29T04:03:48Z
- [harness](evidence/harness-main.cpp) / [CMakeLists](evidence/harness-CMakeLists.txt) /
  [component と tag の差分 0 行](evidence/component-vs-tag.diff)（ライブラリは無改変）

## 未覆盖项

- hardware validation：`NOT RUN`。ToughC5 + UnitNFC の 30 回リセットも、P4 実機の再現も当方では未実施。
- 修正経路の virtual-device validation：`NOT RUN`。C5 profile 不在に加え、保持 SDA を注入できる
  I2C モデルがない。今回の仮想デバイス起動は非回帰の確認に限る。
- write 受信中の ACK 境界、ESP32-S3 の `recover_held_sda_and_resample()` での保持 SDA 注入は未確認。
- 0.3.1 に同梱された他変更（#440、#442、#449 など）は今回の確認範囲外。

## 已发布回复

- <https://github.com/m5stack/M5GFX/issues/424#issuecomment-7250526101>（日本語 1 条。issue は OPEN のまま、
  close / push / 他人のリポジトリ変更はしていない）
- 公開記録 permalink（コメント引用）：`9bcc146`
