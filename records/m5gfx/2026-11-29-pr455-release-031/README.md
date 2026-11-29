# M5GFX #455：0.3.1 发布合并（develop → master）

- 日期：`2026-11-29`
- 结果：`PARTIAL`（virtual-device validation：Core2 / StickS3 启动+显示冒烟；host-level test 与
  code-level verification 完成；真机、新板型运行时、打 tag 与 registry 摄入 `NOT RUN`）
- 工作类型：`pr-review`
- 问题来源：[m5stack/M5GFX#455](https://github.com/m5stack/M5GFX/pull/455)，作者 `lovyan03`，
  英文，OPEN；处理前 comments / reviews 均为 0
- 源码版本：PR head `d7b66e807510f9acf6674fac99f72447a8472684`（= `develop` tip，
  合入 #454 后）；base `28d47949bdc84f30881623476f555398e2194313`（= `master` tip，
  即 tag `0.3.0`）
- 环境：macOS arm64；ESP-IDF v6.1 本地构建 ESP32 与 ESP32-S3；本机 Device Service 的
  `core2`（`esp32sim`，ILI9342C/E 320×240）与 `sticks3`（`qemu`，ST7789P3 135×240）profile

## 结论

这是一次干净的发布合并：`master` 是 `develop` 的祖先（`develop..master` = 0 个提交），
PR 内容与 `develop` 完全一致，不会丢掉 master 独有的修复；版本号在四处均为 0.3.1
（LGFX 1.3.1）。未发现阻塞合并的问题。

`0.3.0..develop` 的 43 个合并 PR 中，发布说明提到 33 个；未提到的 10 个（#396、#400、#422、
#433、#434、#435、#437、#445、#446、#454）都是内部 board_spec / CI / 告警或编译期防护/
版本号 bump，符合正文只列用户可见变化的写法；#435 的省略作者已在 #454 解释。

用 PR head 源码分别构建 ESP32（Core2）与 ESP32-S3（StickS3）冒烟固件，在本机虚拟设备上
启动：Core2 自动识别为 `M5StackCore2`（`board=2`，320×240），StickS3 识别为
`board_M5StickS3`（`board=26`，135×240），两者 `init=1` 且画面为程序绘制的图形
（截图 SHA256 见下）。host 侧 `npm run verify` 全通过（catalog、Node、34/34 C++ 测试），
上游 77/77 检查 pass。

发布顺序提醒：M5Unified 的 0.3.1 bump（m5stack/M5Unified#459）仍是 OPEN，且要求
M5GFX >= 0.3.1；M5Unified 最新发布还是 0.3.0。M5GFX 0.3.1 应先打 tag/发布，或两者同时发布，
否则正文里 "Needs the M5Unified with the same fix" 的配套修复对只升级 M5GFX 的用户不生效。

## 关键证据

- 合并事实：`master` = tag `0.3.0` = `28d4794`；`develop` = `d7b66e8`；
  `master..develop` 107 个提交，`develop..master` 0 个提交；`git diff --stat` 118 files,
  +3848/−6947。
- 版本：`library.properties` / `library.json` / `idf_component.yml` = 0.3.1；
  `src/lgfx/v1/gitTagVersion.h` = LGFX 1.3.1。
- 构建：ESP-IDF v6.1，`esp32` 16 MB / `esp32s3` 8 MB；库源码未改，只替换 example 的
  `main.cpp` 冒烟 harness。
- 虚拟设备：`core2` 会话 `ef15f4f8793a473aae6133f02a436f82`（merged
  `831d56a2…77af07`，画面 `e78ea310…66ac0be`）；`sticks3` 会话
  `78de13a9b7dc4c54b6ef6e59b4e00a2d`（merged `4a9200b0…40840a`，画面
  `16298fe3…6f510`）。
- 串口：`[Autodetect] M5StackCore2` / `[Autodetect] board_M5StickS3`，
  `init=1 board=2 width=320 height=240` / `init=1 board=26 width=135 height=240`。
- host：`extras/board_spec` 的 `npm run generate` 无漂移，`npm run verify` →
  catalog passed / Node tests passed / C++ 34 passed。
- CI：77/77 项全部 pass（head `d7b66e8`）。

## 文件

- `report.md`：完整报告（合并完整性、发布说明覆盖、构建与虚拟设备过程、边界）
- `run.json`：结构化记录
- `evidence/merge-facts.txt`：base/head、提交数、版本字段、43 个合并 PR
- `evidence/pr-metadata.json`：PR 元数据
- `evidence/host-verify.txt`：`npm run verify` 完整输出
- `evidence/ci-status.json`、`evidence/ci-status.txt`：77 项检查
- `evidence/build-info.txt`：构建命令、harness、产物 SHA256、会话与边界
- `evidence/core2-serial.txt`、`evidence/sticks3-serial.txt`：完整串口
- `evidence/core2-frame.png`、`evidence/sticks3-frame.png`：启动后截图
- `evidence/core2-summary.json`、`evidence/sticks3-summary.json`、
  `evidence/virtual-device-summary.json`：设备侧摘要

## 未覆盖项

- hardware validation：`NOT RUN`，本机没有 Core2 / StickS3 实物。
- 虚拟设备冒烟只覆盖“启动 + 板级识别 + 显示初始化 + 绘制”，不逐项验证 0.3.1 的修复；
  Core2 的 ILI9342 sink 没有 RDDPM 读路径和寄存器 reload 窗口，无法观察 #440 的 122 ms 等待。
- 新板型（Unit PoE-P4X、StamP4XHub）与 PaperDIY / StopWatch / Nesso N1 未跑。
- 未验证打 tag、Arduino Library Manager / PlatformIO / ESP 组件 registry 摄入。

## 已发布回复

- <https://github.com/m5stack/M5GFX/pull/455#issuecomment-7250136820>
  （1 条，英文；PR 仍 OPEN，未 close、未 push、未改他人仓库）
- 公开记录 permalink（评论引用）：`a94bce3`
