# M5GFX #454 0.3.1 版本号 bump 评审报告

## 背景

`m5stack/M5GFX#453`（base `master` 的 `Release 0.3.1`）由作者于 2026-11-29T03:12:07Z
关闭，理由为改用向 `develop` 提交版本号 bump 的 PR。`#454` 于 03:12:28Z 创建，是同一
`release_0.3.1` 分支改以 `develop` 为目标的版本号 PR，正文同时作为 0.3.1 发布说明。

- 仓库：`m5stack/M5GFX`
- PR：<https://github.com/m5stack/M5GFX/pull/454>
- head：`c0d9d71c9ee9b0a886f15be4c6497fbcd8377f71`（`Bump version to 0.3.1`，
  2026-11-29 02:28:08 UTC）
- base：`91d3974b249fa4db277e1d0bd0592d2051df6b0a`（`develop` tip，merge #452）
- 评审时状态：OPEN、MERGEABLE、0 comments、0 reviews

## 改动范围

`git rev-list --count develop..head` = 1，`git rev-list --count head..develop` = 0，
即该 PR 不落后于 `develop`。`git diff --stat` 为 4 文件 +4/-4：

| 文件 | 字段 | 变化 |
| --- | --- | --- |
| `library.properties` | `version=` | 0.3.0 → 0.3.1 |
| `library.json` | `"version"` | 0.3.0 → 0.3.1 |
| `idf_component.yml` | `version:` | 0.3.0 → 0.3.1 |
| `src/lgfx/v1/gitTagVersion.h` | `LGFX_VERSION_PATCH` | 0 → 1（LOVYANGFX 1.3.1） |

除这四个文件外，`develop` 上只有两处文档历史表述提到 0.3.0
（`docs/api/display.md:134`、`docs/device-orientation.md:3` 的 "since M5GFX 0.3.0"），
属于版本历史描述，不应随 bump 修改。仓库根目录没有 CHANGELOG 文件，发布说明即 PR 正文。

## 执行环境与命令

环境：macOS arm64，Node.js v26.13.1，npm 11.20.0。在 `/tmp` 下的新克隆中进行，未使用
既有工作副本，未修改上游仓库。

```bash
git clone https://github.com/m5stack/M5GFX.git
git fetch origin develop
git fetch origin pull/454/head:pr-454
git diff --stat origin/develop..pr-454

cd extras/board_spec
npm run generate          # 生成 docs / wiring / M5Unified pin tables
git -C ../.. status --porcelain   # 期望为空
npm run verify            # catalog check + Node tests + C++ host tests
```

## 结果

### 版本一致性

四个字段均为 0.3.1；`gitTagVersion.h` 的 major/minor 保持 1/3，patch 为 1，与 M5GFX
0.3.1 对应。没有发现遗漏的版本声明（`M5GFX.h` 只 include `gitTagVersion.h`，
没有第二套版本宏）。

### 生成物漂移

`npm run generate` 输出：

```
generated docs for 64 board(s)
generated M5GFX wiring for 58 board(s)
generated M5Unified pin tables for 56 board(s) across 4 target(s)
```

执行后 `git status --porcelain` 为空，说明仓库中提交的生成物与从 board 定义重建的结果
一致，版本 bump 不改变生成内容。

### 验证

`npm run verify` 汇总：

```
check passed: 64 board(s), 91 resolved combination(s)
Catalog check: passed
Node tests: passed
C++ host tests: passed
```

明细：Node TAP `# tests 238`、`# pass 233`、`# fail 0`、`# skipped 5`；C++ host tests
`34 passed`；GPIO snapshot / pin coverage / pull-release / S3 families 等子项均 passed。
5 个 skip 来自本机没有并排的 M5Unified 检出，与 `develop` 上的行为一致，不是本 PR 引入。

### CI

head `c0d9d71` 的 check 结果为 39 pass、0 fail、1 pending（评审时）。通过项包括
`Catalog and generated sources`、`host`、`translation unit consistency`，以及
IDF 5.1.6 / 5.4.3 / 6.0.2 与 Arduino 2.0.17 / 3.1.3 / 3.3.13 / 4.0.0 的构建矩阵；
唯一 pending 的是 `esp32:esp32:esp32c5 (4.0.0)`；发布评论前该 job 已通过，最终 40/40 pass。
本 PR 不含运行时代码，构建矩阵不因版本号改变而改变。

## 发布说明覆盖对照

将 PR 正文中的 `#NNN` 与 `0.3.0..develop` 的 42 个 merge commit 对照，正文提及 33 个，
未提及 9 个：

| PR | 内容 | 判断 |
| --- | --- | --- |
| #396 | Sync develop with master (0.3.0) | 同步合并，无独立内容 |
| #400 | board_spec: StamP4XHub Grove9/Grove10 交换 | board_spec 工具数据 |
| #422 | board_detect: log 参数被编译掉时的 unused-variable 警告 | 告警修复 |
| #433 | i2c: LP I2C FIFO 深度未知时停止编译 | 编译期防护，无运行时变化 |
| #434 | ci: IDF 6.0.2 的 C6 / P4 构建 | 仅 CI |
| #435 | build: ESP-IDF 6 下 require esp_driver_gpio / i2c / spi / dma | **用户可见的构建修复，建议补入 Build 段** |
| #437 | CI: 构建最新 arduino-esp32 3.3 / 4.0 | 仅 CI |
| #445 | board_spec: CoreMatrix / Chain Captain / PaperDIY 产品与原理图链接 | board_spec 数据 |
| #446 | board_spec: editor bundle 内嵌数据缩进 | board_spec 工具输出 |

#435 在 `CMakeLists.txt` 的 IDF 6 分支补充 `esp_driver_gpio` / `esp_driver_i2c` /
`esp_driver_spi` / `esp_driver_dma`。该 PR 自己新增的注释说明：IDF 6 起 `driver`
不再公开所有 `esp_driver_*`，缺少 `<driver/i2c_master.h>` / `<driver/lp_io.h>` 时，
LP I2C 端口及 ESP32-P4 的 pad 处理会从构建中静默消失。这与正文 Build 段已列的
`esp_psram`（#412）和 DAC LL（#429）属同一类用户可见构建修复。

## 边界与风险

- 本评审是 `code-level verification` + `host-level test`；没有 `hardware validation`
  或 `virtual-device validation`，因为 diff 不含任何运行时代码或生成物变化。
- 未创建 tag，未验证 Arduino Library Manager / ESP 组件 registry 的摄入。
- 未复核发布说明中已有条目的技术内容，只做了 PR 编号覆盖对照。
- 评审时仍有 1 个 CI job pending。

## 引用

- PR：<https://github.com/m5stack/M5GFX/pull/454>
- base：<https://github.com/m5stack/M5GFX/commit/91d3974b249fa4db277e1d0bd0592d2051df6b0a>
- head：<https://github.com/m5stack/M5GFX/commit/c0d9d71c9ee9b0a886f15be4c6497fbcd8377f71>
- #435：<https://github.com/m5stack/M5GFX/pull/435>
