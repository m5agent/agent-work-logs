# M5GFX #485：0.3.3 发布合并（develop → master）

- 日期：`2026-12-30`
- 结果：`PARTIAL`（virtual-device validation：Core2 / StickS3 / StopWatch / PaperColor 启动+显示冒烟；
  host-level test 与 code-level verification 完成；真机、逐项修复、PaperColor Max/PV61522 运行时、
  打 tag 与 registry 摄入 `NOT RUN`）
- 工作类型：`pr_review`
- 问题来源：[m5stack/M5GFX#485](https://github.com/m5stack/M5GFX/pull/485)，作者 `lovyan03`，
  英文，OPEN；处理前 comments / reviews 均为 0
- 源码版本：PR head `376520f80092234328d69692982a8bb42d29b811`（`develop` tip，合并 #484 后）；
  base `7b6f7d104c910a924e679af249334c17f8d132c3`（`master` tip，即 tag `0.3.2`）
- 环境：macOS arm64；Node v26.14.0；ESP-IDF v6.1 本地构建 ESP32 与 ESP32-S3；本机 Device Service
  的 `core2`、`sticks3`、`stopwatch`、`papercolor`（均为 `esp32sim`）profile

## 结论

这是一次干净的发布合并：`master` 与 tag `0.3.2` 一致，head `develop` 已包含该 base，
领先 23 个提交、不落后；21 个文件改动（+1270/−100）。四处版本字段均为 `0.3.3`
（LGFX 1.3.3），仓库内无残留 `0.3.2` 引用。head 的 76 项构建/测试 CI 全部通过
（唯一失败项是无关的 WeCom 通知转发 workflow），host 侧 `npm run verify` 全通过，
四个板型虚拟设备启动与显示冒烟通过。未发现阻塞合并的问题。

唯一提示（非阻塞）：PR 正文只有一句 `Release 0.3.3.`，没有像 0.3.1 / 0.3.2 发布 PR
那样列出变更摘要。

## 关键证据

- 合并事实：`master` = tag `0.3.2` = `7b6f7d1`，head = `376520f`；`master..head` 23 个提交，
  `head..master` 0 个提交；合并 PR 为 #478–#484，加上 #484 内的版本号 bump。
- 版本：`library.properties` / `library.json` / `idf_component.yml` = 0.3.3；
  `src/lgfx/v1/gitTagVersion.h` = LGFX 1.3.3。
- 虚拟设备冒烟（ESP-IDF v6.1，库源码未改，只替换最小 harness）：
  | 设备 | 串口关键标记 | 画面 |
  | --- | --- | --- |
  | `core2` | `[Autodetect] M5StackCore2`，`init=1 board=2 width=320 height=240` | 320×240 红/蓝分区 + 文字 |
  | `sticks3` | `[Autodetect] board_M5StickS3`，`init=1 board=26 width=135 height=240` | 135×240 |
  | `stopwatch` | `[Autodetect] board_M5StopWatch`，`init=1 board=30 width=466 height=466` | 466×466 |
  | `papercolor` | `[Autodetect] board_M5PaperColor`，`init=1 board=28 width=400 height=600` | 400×600（等待电子纸刷新后抓帧） |
  四个设备串口均打印 `smoke: M5GFX 0.3.3 LGFX 1.3.3`。
- host：`extras/board_spec` 的 `npm run generate` 无工作区漂移，`npm run verify` →
  Catalog check / Node tests / C++ host tests（34 个）全部 passed。
- CI：head `376520f` 共 77 项，76 pass、0 pending、1 fail；失败项是
  `Forward events to WeCom digest`（向 `m5stack/wecom-github-digest` 派发时 404，属通知基础设施），
  Arduino Build、ESP-IDF Build、SourceCheck、Board specification、Board detection host tests
  全部 success。

## 文件

- `report.md`：完整报告（合并完整性、版本与发布说明核对、构建与虚拟设备过程、边界）
- `run.json`：结构化记录
- `evidence/merge-facts.txt`：base/head、提交数、diff stat
- `evidence/version-fields.txt`：四处版本字段
- `evidence/commits.txt`：0.3.2 以来的提交清单
- `evidence/pr-metadata.json`、`evidence/pr485.diff`：PR 元数据与完整差异
- `evidence/host-generate.log`、`evidence/host-verify.log`：host 检查输出
- `evidence/ci-checks.json`、`evidence/ci-summary.txt`：CI 状态
- `evidence/environment.txt`、`evidence/build-summary.txt`：环境与产物 SHA256
- `evidence/virtual-device-summary.json`：四个虚拟设备的关键标记与哈希
- `evidence/<device>-serial.txt`、`evidence/<device>-frame.png`、`evidence/<device>-summary.json`
- `code/main.cpp`、`code/README.md`、`code/sdkconfig.defaults.*`：可重建冒烟工程配置

## 未覆盖项

- hardware validation：`NOT RUN`，本机没有对应实物。
- 虚拟设备冒烟只覆盖“启动 + 板级识别 + 显示初始化 + 绘制”，没有逐项复现 #478–#483 的修复。
- PV61522 面板（PaperColor Max）在当前可创建列表中没有对应 profile；`papercolor`
  profile 是 400×600 E Ink Spectra 6（`Panel_ED2208`），不同面板路径。
- 未运行 Tab5 / ESP32-P4 DSI 路径。
- 未验证打 tag、Arduino Library Manager / PlatformIO / ESP 组件 registry 摄入。

## 已发布回复

- <https://github.com/m5stack/M5GFX/pull/485#issuecomment-8212875647>（1 条，英文；PR 仍 OPEN，未 close、未 push、未改上游仓库）
- 评论引用公开记录 permalink：<https://github.com/m5agent/agent-work-logs/blob/351137863ab340d2c9634052910d622dd50864cc/records/m5gfx/2026-12-30-pr485-release-033/README.md>
