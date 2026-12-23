# M5Unified #466 GCC 15 / picolibc 向け 0.3.2 ビルド確認報告

## 背景

- 来源：[m5stack/M5Unified#466](https://github.com/m5stack/M5Unified/issues/466)（英文、`OPEN`）。
- 2026-12-17 に m5agent が `Power_Class.inl` の未限定 `isfinite` を確認し、`#include <cmath>` と
  `std::isfinite` への変更を提案。作者 `workFLOw42` が picolibc 根因を提示し、
  PR `#467` が同じ修正でマージされた。
- 2026-12-23 の新コメント（ainyan03）：`M5Unified 0.3.2` に修正が含まれたので 0.3.2 へ更新し、
  GCC 15 / picolibc でビルドを確認し、問題なければ Issue を閉じてほしい。
- 目标：公開タグ 0.3.2 のソースを GCC 15.2.0 / picolibc で実際にビルドし、修正が有効で
  ビルドが通ることを確認する。

## 結論

- 状態：`PASS`（build + code-level verification）；`hardware validation` / `virtual-device validation` NOT RUN。
- `M5Unified 0.3.2`（`9aac9ffe76ad186583d9a155dc45bb98e551976c`）の
  `src/utility/Power_Class.inl` は `#include <cmath>` を含み、旧来の未限定呼び出しは
  `std::isfinite(f)`（:3592）と `std::isnan(mv)`（:3873）に変更済み。
- 公開タグ `M5Unified 0.3.2` と `M5GFX 0.3.2` を ESP-IDF v6.1（GCC 15.2.0、picolibc 既定）で
  `esp32s3` 向けにビルドし、`M5Unified.cpp` が `-specs=.../picolibc.specs` 付きでコンパイルされ、
  ビルドが exit 0 で完了した。
- 対照実験でも、同じコンパイラ・specs で未限定 `isfinite` は原エラーを再現し、
  `std::isfinite` は成功した。picolibc 経路での修正は有効。
- Issue は `OPEN` のまま。当方は外部 Issue をクローズしないため、確認結果を返信し、
  クローズ判断を先方に委ねる。

## 証拠

### ソース確認

- `M5Unified 0.3.2`（`9aac9ffe76ad186583d9a155dc45bb98e551976c`）：
  - `src/utility/Power_Class.inl:12`：`#include <cmath>`
  - `src/utility/Power_Class.inl:3592`：`if (std::isfinite(f))`
  - `src/utility/Power_Class.inl:3873`：`if (std::isnan(mv)) {`
- `M5GFX 0.3.2`：`7b6f7d104c910a924e679af249334c17f8d132c3`。
- PR `#467`：MERGED、merge commit `33719c414027a6ebc05360f5b53bb45dc4190269`、
  変更ファイルは `src/utility/Power_Class.inl`。

### ビルド

- 環境：macOS arm64、ESP-IDF `v6.1`（`fff9895c82d744c7237be8847347bdd1b07c6643`）、
  `IDF_COMPONENT_MANAGER=0`、コンパイラ `xtensa-esp32s3-elf-g++`（crosstool-NG
  `esp-15.2.0_20251204`、GCC 15.2.0）、target `esp32s3`。
- 設定：`CONFIG_LIBC_PICOLIBC=y`、`CONFIG_LIBC_PICOLIBC_NEWLIB_COMPATIBILITY=y`。
- プロジェクト：`code/` の最小 `main`（`M5.begin(M5.config())` + `M5.update()`）と
  `components/` に浅クローンした 0.3.2 タグの M5Unified / M5GFX。
- コマンド：`source <ESP-IDF v6.1>/export.sh && export IDF_COMPONENT_MANAGER=0 && idf.py build`。
- `M5Unified.cpp` のコンパイルは `@"<BUILD>/toolchain/cxxflags"` 経由で
  `-specs=<BUILD>/specs/picolibc.specs` と `-std=gnu++26` を使用し、picolibc の include が
  libstdc++ include より前に置かれる構成。
- 結果：`[1090/1100] Building CXX object esp-idf/M5Unified/.../M5Unified.cpp.obj`、
  `[1098/1100] Linking CXX executable issue466_verify.elf`、
  `Project build complete`（exit 0）。
- 成果物：`issue466_verify.bin` 455328 bytes、SHA-256
  `26c6817c7eb14560ee82fba5ac3ac9b5fbf3f13a89915d93b0e9b471e9b18092`。

### 対照コンパイル（GCC 15.2.0 + picolibc.specs）

- 旧コード `#include <cmath>` + `#include <math.h>` + 未限定 `isfinite(f)`：
  `error: 'isfinite' was not declared in this scope; did you mean 'std::isfinite'?`（exit 1、原エラーと一致）。
- 新コード `#include <cmath>` + `std::isfinite(f)`：exit 0。

## 検証結果

| 层级 | 状态 | 根拠 |
| --- | --- | --- |
| code-level | PASS | 0.3.2 に `<cmath>` と `std::isfinite` / `std::isnan` が存在 |
| build | PASS | 公開タグ 0.3.2 を ESP-IDF v6.1（GCC 15.2.0 + picolibc）で build exit 0 |
| hardware | NOT RUN | コンパイル時問題で実機検証すべき挙動なし |
| virtual-device | NOT RUN | コンパイル時問題で実行時挙動なし。仮想デバイス実行は不要 |

## 検証境界

- 確認したのは ESP-IDF v6.1 の標準 picolibc ビルド経路であり、ESPHome 2026.12.1 /
  PlatformIO（Arduino-ESP32 4.0.0 + `picolibc.specs`）の実プロジェクトビルドは未実行。
  同じ GCC 15.2.0 と picolibc.specs の対照コンパイルで修正の有効性は確認している。
- Arduino-ESP32 3.3.12 への固定解除は、今回のビルドで固定不要なことを確認した範囲では問題ないが、
  実プロジェクトの ESPHome 側検証は `NOT RUN`。
- 生成物は検証用で、フラッシュ・実機実行・仮想デバイス起動は行っていない。

## リスクと回滚

- 上流リポジトリへの push、ファイル変更、Issue のクローズは行っていない。
- 検証は一時ディレクトリで行い、公開タグ 0.3.2 をそのまま使用。副作用なし。
