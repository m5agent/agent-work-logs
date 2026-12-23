# M5Unified #466 0.3.2 リリース後の GCC 15 / picolibc ビルド確認

- 日期：`2026-12-23`
- 结果：`PASS`（build / code-level verification；`hardware validation`・`virtual-device validation` NOT RUN）
- 工作类型：`issue` follow-up
- 问题来源：[m5stack/M5Unified#466](https://github.com/m5stack/M5Unified/issues/466)
- 対象リリース：`M5Unified 0.3.2`（`9aac9ffe76ad186583d9a155dc45bb98e551976c`）、
  `M5GFX 0.3.2`（`7b6f7d104c910a924e679af249334c17f8d132c3`）
- 環境：macOS arm64；ESP-IDF `v6.1`（`fff9895c82d744c7237be8847347bdd1b07c6643`）、
  Xtensa GCC `15.2.0`（`esp-15.2.0_20251204`）、`CONFIG_LIBC_PICOLIBC=y`、target `esp32s3`

## 結論

ainyan03 の新コメントは、`M5Unified 0.3.2` に `#467` の修正が入ったので 0.3.2 へ更新し、
GCC 15 / picolibc でビルドを確認して問題なければ Issue を閉じてほしいという依頼。

`M5Unified 0.3.2` の `src/utility/Power_Class.inl` は `#include <cmath>` を追加し、
未限定の `isfinite` / `isnan` を `std::isfinite` / `std::isnan` に変更済み。公開タグ 0.3.2 と
M5GFX 0.3.2 を ESP-IDF v6.1（GCC 15.2.0、picolibc 既定）の `esp32s3` 向けにビルドし、
`M5Unified.cpp` が `-specs=.../picolibc.specs` 付きでコンパイルされ、
`issue466_verify.elf` / `.bin` まで正常終了した（exit 0）。

## 証拠の要約

- ソース：`Power_Class.inl:12` に `#include <cmath>`、`:3592` に `std::isfinite(f)`、
  `:3873` に `std::isnan(mv)`。
- ビルド：ESP-IDF v6.1 + GCC 15.2.0 + picolibc、`esp32s3`、`M5Unified 0.3.2` +
  `M5GFX 0.3.2` で `idf.py build` が exit 0。`issue466_verify.bin` は 455328 bytes、
  SHA-256 `26c6817c7eb14560ee82fba5ac3ac9b5fbf3f13a89915d93b0e9b471e9b18092`。
- 対照実験：同じ GCC 15.2.0 + `picolibc.specs` で旧い未限定 `isfinite` は再現どおり失敗し、
  `std::isfinite` は成功。
- `hardware validation` / `virtual-device validation`：NOT RUN（コンパイル時問題で
  実行時に検証すべき挙動がないため）。

## 未確認

- ESPHome 2026.12.1 / PlatformIO の実プロジェクトでのビルド：`NOT RUN`（本機に環境なし）。
- Issue のクローズ操作：実施していない（当方は外部 Issue をクローズしない。`OPEN` のまま）。

## ファイル

- `report.md`：詳細報告
- `run.json`：構造化記録
- `code/`：最小 ESP-IDF v6.1 検証プロジェクト
- `evidence/source-facts.txt`：0.3.2 の関連ソース位置とリリース commit
- `evidence/build-summary.txt`：ビルド環境、picolibc specs、コンパイルログ、成果物
- `evidence/picolibc-control.txt`：GCC 15.2.0 + picolibc specs の対照コンパイル
- `evidence/reply.md`：投稿した英文返信（1 条）

## 已发布回复

- <https://github.com/m5stack/M5Unified/issues/466#issuecomment-7987520343>（1 条，英文；Issue 仍 `OPEN`，未关闭、未 push 上游、未改他人仓库）
- 回复中引用的公开记录：commit `96ef412780fc9f91d2d416f5c9080af53d9b3e37`
