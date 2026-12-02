# M5Unified #461 报告

## 1. 条目与现象

- 仓库/编号：`m5stack/M5Unified#461`，标题「Arduino IDE 2.3.11 でエラーになる」
- 作者：Senshu-hiro2，创建于 2026-12-02T08:28:01Z，状态 `OPEN`，此前 0 条评论
- 书写语言：日语（标题与正文均为日语，回复使用日语）
- 现象：M5Unified 0.3.1 + M5GFX 0.3.1，在 Arduino IDE 2.3.11（m5stack 板卡包 esp32 3.3.10，
  工具链 `esp-x32/2601`，g++ 14.2.0）链接失败；同一工程在 PlatformIO 与 0.3.0 上正常。

关键日志（作者提供）中的未定义符号：

```
undefined reference to `M5'                                   (bgm.cpp, breakout.cpp, main.cpp, itest.cpp, session.cpp, zelda.cpp)
undefined reference to `m5::M5Unified::update()'              (main.cpp)
undefined reference to `m5::M5Unified::_setup_pinmap(...)'
undefined reference to `m5::M5Unified::_setup_i2c(...)'
undefined reference to `m5::M5Unified::_setup_led(...)'
undefined reference to `m5::M5Unified::addDisplay(...)'
undefined reference to `m5::M5Unified::_begin(...)'
undefined reference to `m5::M5Unified::_begin_audio(...)'
undefined reference to `m5::M5Unified::_begin_rtc_imu(...)'
undefined reference to `m5::M5Unified::_default_fallback_board()'
```

同一个链接行里**包含** `libraries\M5Unified\M5Unified.cpp.o`，但上述符号一个都没有解析出来。
这表示该对象文件没有提供 M5Unified 的任何实现符号；仅凭这一点不能断定是库源码的问题。

## 2. 方法

在本机用 arduino-cli 复现同等构建条件（不使用虚拟设备：本条是构建/链接问题，没有运行行为）：

1. 用 Arduino Library Manager 把 M5Unified 0.3.1、M5GFX 0.3.1 安装到一个**临时空 sketchbook**，
   与作者的安装路径隔离，避免沿用任何旧对象。
2. 安装与作者一致的板卡包 `m5stack:esp32@3.3.10`（其声明工具链为 `esp-x32 2601`，
   实测 `xtensa-esp-elf-g++ 14.2.0`），另装 `esp32:esp32@3.3.13` 做对照。
3. 构建对象：
   - 最小 sketch：`M5.config()` → `M5.begin(cfg)` → `M5.Display.println()` + `M5.update()`；
   - 作者公开工程 `ADdevx/AD-Arcade-M5StickCPlus2` @ `5f37f2f` 的 `src/`（即日志中同一组
     `bgm.cpp` … `zelda.cpp` + `src.ino`），原样作为 sketch。
4. 板卡 `m5stack_stickc_plus2`（FQBN：`m5stack:esp32:m5stack_stickc_plus2` /
   `esp32:esp32:m5stack_stickc_plus2`），`arduino-cli compile -v` 保留完整命令行。
5. 用 `nm -C` 检查成功构建产物中的 `M5Unified.cpp.o`。

命令（临时目录，仅本机）：

```
arduino-cli lib install "M5Unified@0.3.1"      # 会一并安装 M5GFX 0.3.1
arduino-cli core install m5stack:esp32@3.3.10  # 额外 board_manager URL：m5stack 官方 index
arduino-cli compile --fqbn m5stack:esp32:m5stack_stickc_plus2 <sketch> -v
```

## 3. 结果

| 构建 | 核心 | 库 | 结果 |
| --- | --- | --- | --- |
| 最小 sketch | `m5stack:esp32@3.3.10`（g++ 14.2.0 / tools 2601） | M5Unified 0.3.1 + M5GFX 0.3.1 | PASS（链接成功） |
| 报告者工程 `src/`（`5f37f2f`） | `m5stack:esp32@3.3.10` | M5Unified 0.3.1 + M5GFX 0.3.1 | PASS：1,175,027 bytes（35%），RAM 87,720 bytes |
| 报告者工程 `src/` | `esp32:esp32@3.3.13` | M5Unified 0.3.1 + M5GFX 0.3.1 | PASS：1,168,122 bytes（34%） |

- 成功产物的 `libraries/M5Unified/M5Unified.cpp.o`：`nm -C` 可见 `M5`（B）、
  `m5::M5Unified::update()`（T）、`M5Timer::*` 等实现符号。
- 安装包事实：`M5Unified/library.properties` = `version=0.3.1`，
  `depends=M5GFX (>=0.3.1)`；`src/M5Unified.cpp` = 3,038 bytes，包含 40 个 `*.inl`
  实现文件（单一翻译单元）。M5GFX = `0.3.1`。
- 对照：M5Unified 0.3.1 + M5GFX 0.3.0 也能链接成功（说明不是两库版本混用导致的未定义符号）。

结论：**公开的 0.3.1 库在作者使用的核心版本与板卡上能够正常链接**，故障不能归因于库内容。
作者日志的特征（对象在链接行中却不贡献任何 M5Unified 符号）更符合本机安装/构建缓存异常，
但这只是待验证方向，**根因未定位**。

## 4. 未定位的根因与可区分检查

无法在本机复现 Windows + Arduino IDE 2.3.11 环境，因此不给出根因断言。回复中请作者区分：

1. 安装是否完整：`M5Unified\src\M5Unified.cpp` 是否为 3,038 bytes、`src\utility\**\*.inl`
   是否存在。若该 .cpp 为空，编译会“成功”但对象为空，正好是本次的链接错误形态。
2. 是否旧对象残留：删除 `%LOCALAPPDATA%\arduino\sketches\<sketch-hash>` 后重新构建
   （作者日志里的 hash 为 `F604BE8DAB6C0FFFFEA6053756741871`）。若因此恢复，即为缓存问题。
3. 重新安装 M5Unified / M5GFX 后仍失败时，提供开启“编译时详细输出”后的
   `M5Unified.cpp` 编译命令行与 `M5Unified.cpp.o` 链接行。

另提醒：0.3.1 的 `library.properties` 要求 M5GFX >= 0.3.1，残留 0.3.0 时也应先排除。

## 5. 已发布回复（日语，1 条）

> 0.3.1 でのリンクエラーについて、公開されている 0.3.1 の組み合わせでは再現しませんでした。
> 確認した内容を共有します。
>
> **結論**
> M5Unified 0.3.1 + M5GFX 0.3.1 は、報告いただいたのと同じ m5stack ボードパッケージ 3.3.10
> （esp-x32 2601 / xtensa-esp-elf g++ 14.2.0）と M5StickC Plus2 の組み合わせで、こちらでは
> 正常にリンクできました。一方、いただいたログでは `M5Unified.cpp.o` がリンク対象に含まれて
> いるのに、その中の M5Unified のシンボル（`M5`、`m5::M5Unified::update()`、`_setup_pinmap`
> など）が 1 つも解決されていません。この形は、ライブラリ本体ではなく、インストールされた
> ファイルかビルドキャッシュの側が壊れているときに出ます。
>
> **証拠レベル**
> code-level verification（ホスト上でのビルド・リンク検証）。実機での動作確認と、
> Windows / Arduino IDE 2.3.11 でのビルドは未実施です。
>
> **確認した内容**
> - 環境: macOS arm64、arduino-cli 1.6.0、`m5stack:esp32@3.3.10`（esp-x32 2601、g++ 14.2.0）、
>   `esp32:esp32@3.3.13`。ライブラリは Arduino Library Manager から M5Unified 0.3.1 /
>   M5GFX 0.3.1 を新規インストール（既存のビルド成果物を引き継がない一時 sketchbook）。
> - 最小スケッチ（`M5.config()` → `M5.begin(cfg)` → `M5.update()`）: 両方のコアでリンク成功。
> - 公開リポジトリ `ADdevx/AD-Arcade-M5StickCPlus2`（`5f37f2f`）の `src/` をそのまま sketch と
>   して `m5stack:esp32:m5stack_stickc_plus2` でビルド: リンク成功（1,175,027 bytes / 35%）。
>   ログにある `bgm.cpp` などのオブジェクトも含めて最後まで通りました。
> - 成功したビルドの `M5Unified.cpp.o` を `nm -C` で確認: `M5`（B）と
>   `m5::M5Unified::update()`（T）が存在。
> - 0.3.1 の `src/M5Unified.cpp` は 3,038 bytes で、40 個の `*.inl` を取り込む単一翻訳単位です。
>
> **お願い（切り分け）**
> 1. `%USERPROFILE%\Documents\Arduino\libraries\M5Unified\src\M5Unified.cpp` のサイズ
>    （0.3.1 は 3,038 bytes）と、`src\utility` 以下に `*.inl` があるかご確認ください。
> 2. `%LOCALAPPDATA%\arduino\sketches\F604BE8DAB6C0FFFFEA6053756741871` を削除して再ビルドして
>    みてください（古い/途中のオブジェクトが残っている場合の切り分けになります）。
> 3. それでも直らない場合、M5Unified / M5GFX を一度削除して 0.3.1 を入れ直し、
>    「ファイル > 環境設定 > コンパイル時の詳細出力」を有効にして、
>    `M5Unified.cpp` をコンパイルしている行と `M5Unified.cpp.o` がリンクされる行を貼ってください。
>
> **未確認**
> - Windows / Arduino IDE 2.3.11 の GUI ビルドと実機動作は未確認です。
> - 0.3.1 は M5GFX 0.3.1 を要求します（`depends=M5GFX (>=0.3.1)`）。M5GFX が 0.3.0 のまま
>   残っていないかも併せてご確認ください。
>
> 検証ログ: https://github.com/m5agent/agent-work-logs/blob/0edded945c54f878755bca1825bc2ce121425061/records/m5unified/2026-12-02-issue461-arduino-link/report.md

## 6. 边界与规矩

- 只读：未改他人仓库、未 push 上游、未关闭 issue。
- 只发 1 条回复，日语，与条目语言一致。
- 证据等级如实标为 code-level verification；NOT RUN 项单独列出。
- 记录中只保留公开信息；未写入作者本机路径以外的任何内部端点或设备标识。
