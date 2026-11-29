# M5GFX #455（0.3.1 发布合并）评审报告

## 1. 任务背景

m5stack/M5GFX#455 是 `lovyan03` 把 `develop` 合入 `master` 的发布 PR，标题 `0.3.1`。
`master` 上一次发布是 0.3.0（tag `28d4794`，PR #395）。此前的 #453（release 分支 → master）
已被作者关闭并改为向 `develop` 提版本号 bump（#454）；#454 合入后 4 分钟，本 PR 被创建，
内容是 `develop` 相对 `master` 的全部累计改动。

评审目标：确认这次合并是否干净、版本与发布说明是否自洽、是否有阻塞问题，并给出可执行的
验证证据。

## 2. 条目状态与改动范围

- 状态：OPEN、非草稿、`MERGEABLE`；处理前后 comments / reviews 均为 0，m5agent 未回复过。
- base `master` `28d47949bdc84f30881623476f555398e2194313` = tag `0.3.0`。
- head `develop` `d7b66e807510f9acf6674fac99f72447a8472684` = 合并 #454 后的 tip。
- `git diff --stat master develop`：118 files，+3848/−6947；删除的大头是
  `extras/board_spec/dist/board_spec_editor.html`（6481 行，改为 `npm run editor` 本地生成）。

## 3. 发布完整性核对

### 3.1 不会丢失 master 独有提交

- `git rev-list --count master..develop` = 107
- `git rev-list --count develop..master` = 0
- `merge-base` = `28d4794` = master tip

即 master 是 develop 的严格祖先，这个 PR 是把已评审内容整体推进到发布分支，不存在两边各自
演化后被“合并覆盖”的风险。

### 3.2 版本号

| 文件 | 值 |
| --- | --- |
| `library.properties` | `version=0.3.1` |
| `library.json` | `0.3.1` |
| `idf_component.yml` | `0.3.1` |
| `src/lgfx/v1/gitTagVersion.h` | `LGFX_VERSION_PATCH 1`（LOVYANGFX 1.3.1） |

与 #454 已核验的 bump 一致；本 PR 的这份内容就是 #454 的提交。

### 3.3 发布说明与合并 PR 覆盖

`0.3.0..develop` 共 43 个合并 PR，正文提到 33 个。未提到的 10 个：

| PR | 内容 | 判断 |
| --- | --- | --- |
| #396 | sync master 0.3.0 | 内部分支同步 |
| #400 | StamP4XHub Grove 目录 | board_spec 内部 |
| #422 | 日志变量告警清理 | 编译期 |
| #433 | LP FIFO 长度 guard | 编译期防护 |
| #434 | CI IDF6 LP | CI |
| #435 | ESP-IDF 6 驱动 REQUIRES | 编译期防护；作者在 #454 说明 `esp_lcd` 已传递这些组件，跳过是有意的 |
| #437 | CI Arduino latest | CI |
| #445 / #446 | board_spec 链接 / bundle 缩进 | 文档/工具 |
| #454 | 版本号 bump 本身 | 元数据 |

因此没有发现“用户可见修复漏记”；正文的分节（New boards / Board detection / PaperDIY /
ModuleDisplay / Touch / ESP32 SPI / I2C / GPIO / timing / S2 / Build / Internal）与 diff 主题一致。

### 3.4 跨仓库依赖

正文两处写 "Needs the M5Unified with the same fix/change"：

- StickS3 gpio2 修复（M5GFX #449）对应 M5Unified #453（gpio3）；
- PaperDIY G45 / FPC 改动（M5GFX #447）对应 M5Unified #451。

M5Unified 的 0.3.1 bump 仍以 m5stack/M5Unified#459 处于 OPEN，要求 M5GFX >= 0.3.1；
M5Unified 最新发布仍是 0.3.0（2026-11-06）。所以 M5GFX 0.3.1 应先发布或与 M5Unified 0.3.1
同时发布，否则只升级 M5GFX 的用户拿不到配套的另一半修复。这不阻塞本 PR 合并。

## 4. 验证

### 4.1 host-level test（PR head 实跑）

```
cd extras/board_spec
npm run generate     # 无工作区漂移
npm run verify
```

结果：catalog check passed、Node tests passed、C++ test programs 34/34 passed
（完整输出 `evidence/host-verify.txt`）。

### 4.2 上游 CI

head `d7b66e8` 的 77 项检查全部 pass，覆盖 Arduino-ESP32 2.0.17 / 3.1.3 / 3.3.13 / 4.0.0、
ESP-IDF 5.1.6 / 5.4.3 / 6.0.2 / 6.1 的 esp32 / S3 / C3 / C5 / C6 / C61 / H2 / P4、
catalog 与 host 测试（`evidence/ci-status.txt`）。

### 4.3 virtual-device validation（冒烟，非逐项修复验证）

构建：PR head 源码，ESP-IDF v6.1；两个 target 各建一个最小工程，只把 example 的 `main.cpp`
换成同一个冒烟 harness（`M5GFX::init()` → 打印 board/宽高 → 画红蓝分区、白框和文字），
库源码未改。用 esptool 合并为从 0x0 启动的镜像后交给本机 Device Service：

| 设备 | runtime | 串口 | 画面 |
| --- | --- | --- | --- |
| `core2` | `esp32sim` | `[Autodetect] M5StackCore2`，`init=1 board=2 width=320 height=240` | 320×240，sha256 `e78ea310…66ac0be` |
| `sticks3` | `qemu` | `[Autodetect] board_M5StickS3`，`init=1 board=26 width=135 height=240` | 135×240，sha256 `16298fe3…6f510` |

两张截图都是红左半 + 深蓝右半 + 白框 + `M5GFX 0.3.1 / init=1 / board=N / WxH` 文字，
说明板级自动识别、显示初始化和绘制路径在 0.3.1 树上仍工作。

必须说明边界：这是**发布树冒烟**，不是对 0.3.1 各项修复的验证。特别是 Core2 的
ILI9342 sink 没有 RDDPM 读路径，也没有 reset 后的寄存器 reload 窗口（#440 评审已记录的
模型缺口），因此 #440 的 122 ms 等待在这里观察不到。

## 5. 结论

- 合并干净：master 是 develop 祖先，无独有提交；
- 版本 0.3.1 / LGFX 1.3.1 四处一致；
- 发布说明覆盖了全部用户可见合并，未提及项均属内部/CI/guard/版本 bump；
- host 与 CI 全绿，两个代表板型（ESP32 + ESP32-S3）虚拟设备启动与显示冒烟通过；
- 未发现阻塞合并的问题；
- 唯一提醒是发布顺序：M5GFX 0.3.1 须先于（或同时于）M5Unified 0.3.1 发布。

## 6. 未覆盖项与风险

- hardware validation：`NOT RUN`，本机无 Core2 / StickS3 实物。
- 只跑一次冷启动 + 一次抓帧，没有热复位、连续启动、触摸、SD、背光、音频回归。
- 新板型 Unit PoE-P4X（158）、StamP4XHub 无可用 profile；PaperDIY / StopWatch / Nesso N1
  未跑。因此新增板级代码只有编译与静态核对，没有运行时证据。
- 未验证打 tag、Arduino Library Manager / PlatformIO / ESP 组件 registry 摄入，也未验证
  `dist/` 删除后文档站点/编辑器构建链在仓库外的行为。
- 发布说明的技术内容只做了主题与 PR 号覆盖核对，没有逐条重跑各 PR 的原始复现。
