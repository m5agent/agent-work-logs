# M5Unified #461 条目摘要

- URL: <https://github.com/m5stack/M5Unified/issues/461>
- 标题: Arduino IDE 2.3.11 でエラーになる
- 作者: Senshu-hiro2
- 创建: 2026-12-02T08:28:01Z
- 状态: OPEN
- 评论: 0（截至阅读时）
- 语言: 日语

## 报告的现象

M5Unified 0.3.1 / M5GFX 0.3.1 を Arduino IDE 2.3.11 + m5stack ボードパッケージ esp32 3.3.10
（`packages/m5stack/tools/esp-x32/2601`）でビルドすると、リンク時に以下の未定義参照が出る。
同じソースで PlatformIO（0.3.1 / 0.3.0）と Arduino IDE の 0.3.0 は成功する。

```
undefined reference to `M5'
undefined reference to `m5::M5Unified::update()'
undefined reference to `m5::M5Unified::_setup_pinmap(lgfx::boards::board_t)'
undefined reference to `m5::M5Unified::_setup_i2c(lgfx::boards::board_t)'
undefined reference to `m5::M5Unified::_setup_led(lgfx::boards::board_t)'
undefined reference to `m5::M5Unified::addDisplay(m5gfx::M5GFX&)'
undefined reference to `m5::M5Unified::_begin(m5::M5Unified::config_t const&)'
undefined reference to `m5::M5Unified::_begin_audio(m5::M5Unified::config_t&)'
undefined reference to `m5::M5Unified::_begin_rtc_imu(m5::M5Unified::config_t const&)'
undefined reference to `m5::M5Unified::_default_fallback_board()'
```

链接行（作者日志の抜粋、パスは省略）:

```
... -Wl,--start-group <sketch objects> "libraries\M5Unified\M5Unified.cpp.o" ... -Wl,--end-group ...
```

つまり `M5Unified.cpp.o` はリンク対象に含まれているが、M5Unified 側のシンボルが 1 つも
解決されていない。

## 作者の環境（本文より）

| 環境 | ライブラリ | 結果 |
| --- | --- | --- |
| PlatformIO | M5Unified 0.3.1 / M5GFX 0.3.1 | OK |
| PlatformIO | M5Unified 0.3.0 / M5GFX 0.3.0 | OK |
| Arduino IDE | M5Unified 0.3.1 / M5GFX 0.3.1 | NG（リンクエラー） |
| Arduino IDE | M5Unified 0.3.0 / M5GFX 0.3.0 | OK |

対象プロジェクト（公開）: `ADdevx/AD-Arcade-M5StickCPlus2`、ログ中のソースは `src/` 配下の
`bgm.cpp` / `breakout.cpp` / … / `zelda.cpp` と `src.ino`。
