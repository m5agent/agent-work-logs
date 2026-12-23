# M5GFX #477（0.3.2 发布合并）评审报告

## 1. 任务背景

`m5stack/M5GFX#477` 是 `lovyan03` 把 `develop` 合入 `master` 的发布 PR，标题 `0.3.2`。
`master` 上一次发布是 0.3.1（tag `504242a`，PR #455）；随后 #476（Bump version to 0.3.2）
在 2026-12-23 合入 `develop`，本 PR 随即创建，内容是 `develop` 相对 `master` 的累计改动。

评审目标：确认这次合并是否干净、版本与发布说明是否自洽、是否有阻塞问题，并给出可执行的
验证证据。

## 2. 条目状态与改动范围

- 状态：OPEN、非草稿、`MERGEABLE`；处理前后 comments / reviews 均为 0，m5agent 未回复过。
- base `master` `504242a08f9f0518455596316cd83e92c66aeb10` = tag `0.3.1`。
- head `develop` `c2bf449bcbe5f378c75c0a4a3205f58f9d84a465` = 合并 #476 后的 tip。
- `git diff --stat master develop`：56 files，+2851/−194（新增 PaperColor Max、
  M5Roller72 板级支持与 PV61522 面板、DSI 多缓冲/翻页 API、冷启动 IOE1 等待、
  Light_PWM 重初始化、SPI quad PSRAM 限速等）。

## 3. 发布完整性核对

### 3.1 不会丢失 master 独有提交

- `git rev-list --count master..develop` = 38（20 个普通提交 + 17 个合并提交 + #476 合并）
- `git rev-list --count develop..master` = 1
- `merge-base` = `d7b66e8`（0.3.1 的 develop tip）
- `master` 上唯一不在 `develop` 的提交是 `504242a Merge pull request #455 from
  m5stack/develop`，即 0.3.1 发布合并提交；`git diff --stat master 0.3.1` 为空，
  没有 master 独有的文件改动会在合并中丢失。

### 3.2 版本号

| 文件 | 值 |
| --- | --- |
| `library.properties` | `version=0.3.2` |
| `library.json` | `0.3.2` |
| `idf_component.yml` | `0.3.2` |
| `src/lgfx/v1/gitTagVersion.h` | `LGFX_VERSION_PATCH 2`（LOVYANGFX 1.3.2） |

与 #476 已核验的 bump 一致；本 PR 的这份内容就是 #476 的提交。

### 3.3 发布说明与合并 PR 覆盖

`master..develop` 共 17 个合并 PR（`#457`–`#476`，其中 #476 是版本号 bump 本身）。
发布说明正文引用了 16 个 PR 号：`#457 #458 #459 #460 #461 #463 #464 #465 #467 #468
#469 #471 #472 #473 #474 #475`，与除 #476 外的全部合入 PR 一一对应；正文没有引用
不存在的合入 PR，也没有发现用户可见修复漏记。正文按 Boards / Backlight / Display power /
Display (ESP32-P4 DSI) / Files (ESP-IDF 6) / SPI / Internal 分节，与 diff 主题一致。

### 3.4 跨仓库依赖

M5Unified 最新发布为 0.3.1；当前没有开放的 M5Unified 0.3.2 版本号 bump PR，
也没有发现本 PR 引入新的跨仓库发布顺序阻塞。

## 4. 验证

### 4.1 host-level test（PR head 实跑）

```
cd extras/board_spec
npm run generate     # 无工作区漂移（git status 为空）
npm run verify
```

结果（Node v22.23.5）：Catalog check passed、Node tests passed、C++ host tests 34/34 passed
（完整输出 `evidence/host-verify.log`）。

### 4.2 上游 CI

head `c2bf449` 的 76 项检查全部 `SUCCESS`，覆盖 Arduino-ESP32
2.0.17 / 3.1.3 / 3.3.13 / 4.0.0、ESP-IDF 5.1.6 / 5.4.3 / 6.0.2 的
esp32 / S3 / C3 / C5 / C6 / C61 / H2 / P4、catalog、host 与 translation unit
consistency（`evidence/ci-status.txt`）。

### 4.3 virtual-device validation（冒烟，非逐项修复验证）

构建：PR head 源码，ESP-IDF v6.1；两个 target 各建一个最小工程，只把 example 的
`main.cpp` 换成同一个冒烟 harness（`M5GFX::init()` → 打印版本与 board/宽高 →
画红蓝分区、白框和文字），库源码未改。用 esptool 合并为从正确偏移启动的镜像后交给
本机 Device Service：

| 设备 | runtime | 串口 | 画面 |
| --- | --- | --- | --- |
| `core2` | `esp32sim` | `[Autodetect] M5StackCore2`，`M5GFX 0.3.2 LGFX 1.3.2`，`init=1 board=2 width=320 height=240` | 320×240，sha256 `228871bf…d62eb3` |
| `sticks3` | `esp32sim` | `[Autodetect] board_M5StickS3`，`M5GFX 0.3.2 LGFX 1.3.2`，`init=1 board=26 width=135 height=240` | 135×240，sha256 `b2931d70…ced2d2` |

两张截图都是红左半 + 深蓝右半 + 白框 + `M5GFX 0.3.2 / init=1 / board=N / WxH` 文字，
说明板级自动识别、显示初始化和绘制路径在 0.3.2 树上仍工作。

必须说明边界：这是**发布树冒烟**，不是对 0.3.2 各项修复的验证。

## 5. 结论

- 合并干净：没有 master 独有的文件改动会丢失；
- 版本 0.3.2 / LGFX 1.3.2 四处一致；
- 发布说明覆盖了 0.3.1 以来全部 16 个功能/修复合并，未提及的 #476 是版本 bump 本身；
- host 与 CI 全绿，两个代表板型（ESP32 + ESP32-S3）虚拟设备启动与显示冒烟通过；
- 未发现阻塞合并的问题。

## 6. 未覆盖项与风险

- hardware validation：`NOT RUN`，本机无 Core2 / StickS3 实物。
- 只跑一次冷启动 + 一次抓帧，没有热复位、连续启动、触摸、SD、背光、音频回归。
- ESP32-P4 DSI 多缓冲/翻页改动（#457/#458/#460/#461）未在 Tab5 上运行。
- 新板型 PaperColor Max（#464）与 M5Roller72（#471/#472）在当前可创建的虚拟设备列表中
  没有对应 profile，只有构建与静态核对，没有运行时证据。
- 未验证打 tag、Arduino Library Manager / PlatformIO / ESP 组件 registry 摄入。
- 发布说明的技术内容只做了主题与 PR 号覆盖核对，没有逐条重跑各 PR 的原始复现。

## 7. 引用

- PR：<https://github.com/m5stack/M5GFX/pull/477>
- base：<https://github.com/m5stack/M5GFX/commit/504242a08f9f0518455596316cd83e92c66aeb10>
- head：<https://github.com/m5stack/M5GFX/commit/c2bf449bcbe5f378c75c0a4a3205f58f9d84a465>

## 8. 已发布回复

- <https://github.com/m5stack/M5GFX/pull/477#issuecomment-7986254581>（1 条，英文；PR 仍 OPEN，未 close、未 push、未改上游仓库）
- 公开记录 permalink（评论引用）：<https://github.com/m5agent/agent-work-logs/blob/0f72dcb37b3f41bc6622c09837e86b06717dd088/records/m5gfx/2026-12-23-pr477-release-032/README.md>
