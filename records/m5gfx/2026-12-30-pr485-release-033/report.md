# M5GFX #485（0.3.3 发布合并）评审报告

## 1. 任务背景

`m5stack/M5GFX#485` 是 `lovyan03` 把 `develop` 合入 `master` 的发布 PR，标题 `Release 0.3.3`。
`master` 上一次发布是 0.3.2（tag `7b6f7d1`，PR #477）；随后 #478–#483 的修复/功能
和 #484（Bump version to 0.3.3）合入 `develop`，本 PR 随即创建。

评审目标：确认合并是否干净、版本字段是否一致、是否有阻塞问题，并给出可复现的验证证据。

## 2. 条目状态与改动范围

- 状态：OPEN、非草稿、`MERGEABLE`；评审时 comments / reviews 均为 0，m5agent 此前未回复。
- base `master`：`7b6f7d104c910a924e679af249334c17f8d132c3` = tag `0.3.2`。
- head `develop`：`376520f80092234328d69692982a8bb42d29b811`，即合并 #484 后的 tip。
- `git rev-list --count master..head` = 23，`head..master` = 0，merge-base = base。
- `git diff --stat master head`：21 files，+1270/−100，涉及：
  - `src/lgfx/v1/panel/Panel_PV61522*`（模式感知抖动、空窗口/残缺扫描线、隔离扫描线）
  - `src/lgfx/v1/LGFXBase.*`、`LGFX_Sprite.hpp`、`Panel.hpp`、`lgfx_fonts.cpp`（旋转裁剪、
    `fillRectAlpha`/`effect`、`writePixels`/`pushPixels` 长度 0、`scroll()`、字体表边界）
  - `Panel_AMOLED.inl`、`extras/board_spec/boards/m5stopwatch.json`、
    `src/board_detect/m5/esp32s3*`（StopWatch CO5300 466×466 与触摸范围）
  - `Bus_SPI.inl`、`Bus_Parallel8/16.hpp`、`Panel_CVBS.inl`、ESP-IDF 6 I2S 头文件回退
  - 四处版本字段。

## 3. 发布完整性核对

### 3.1 不会丢失 master 独有提交

`head..master` = 0，head 已包含 tag `0.3.2` 的全部内容；不存在 master 独有改动会在合并中丢失。

### 3.2 版本号

| 文件 | 值 |
| --- | --- |
| `library.properties` | `version=0.3.3` |
| `library.json` | `0.3.3` |
| `idf_component.yml` | `0.3.3` |
| `src/lgfx/v1/gitTagVersion.h` | `LGFX_VERSION_MAJOR/MINOR/PATCH = 1/3/3`（LOVYANGFX 1.3.3） |

`git grep 0.3.2` 在 head 无残留引用。

### 3.3 发布说明

PR 正文仅为 `Release 0.3.3.`，没有列出 0.3.2 以来的变更摘要（0.3.1 PR #455 与 0.3.2 PR #477
的正文均含详细分节说明）。这是文档完整性上的提示，不构成代码或发布合并阻塞。

0.3.2 以来的合并 PR 为 #478、#479、#480、#481、#482、#483、#484（版本号 bump），均可从
`master..head` 历史追溯。

## 4. 验证

### 4.1 host-level test（PR head 实跑）

```
cd extras/board_spec
npm run generate     # 无工作区漂移
npm run verify
```

结果（Node v26.14.0）：Catalog check passed、Node tests passed、C++ host tests 34/34 passed
（`evidence/host-generate.log`、`evidence/host-verify.log`）。

### 4.2 上游 CI（head `376520f`）

共 77 项：76 pass、0 pending、1 fail。失败项为
`Forward events to WeCom digest`（向 `m5stack/wecom-github-digest` 派发时返回 404，
属通知基础设施，与 PR 内容无关）。Arduino Build、ESP-IDF Build、SourceCheck、
Board specification、Board detection host tests 全部 success（`evidence/ci-checks.json`）。

### 4.3 virtual-device validation（发布树冒烟，非逐项修复验证）

构建：PR head 源码，ESP-IDF v6.1；最小工程只替换 `main/main.cpp` 为统一冒烟 harness
（`M5GFX::init()` → 打印版本与 board/宽高 → 画红蓝分区、白框和文字），库源码未改。
Arduino 侧未在本地重跑，由上游 CI 的 Arduino 矩阵覆盖。

| 设备 | runtime | 串口标记 | 画面 |
| --- | --- | --- | --- |
| `core2` | `esp32sim` | `[Autodetect] M5StackCore2`，`smoke: M5GFX 0.3.3 LGFX 1.3.3`，`init=1 board=2 width=320 height=240` | 320×240，sha256 `9d953803…64bd03` |
| `sticks3` | `esp32sim` | `[Autodetect] board_M5StickS3`，`init=1 board=26 width=135 height=240` | 135×240，sha256 `dee0117a…e60` |
| `stopwatch` | `esp32sim` | `[Autodetect] board_M5StopWatch`，`init=1 board=30 width=466 height=466` | 466×466，sha256 `ce2221e3…408b` |
| `papercolor` | `esp32sim` | `[Autodetect] board_M5PaperColor`，`init=1 board=28 width=400 height=600` | 400×600，sha256 `cc013c3a…db39` |

四个会话均进入 `running`，串口出现上述标记并成功抓帧后停止（`evidence/virtual-device-summary.json`）。
`stopwatch` 的 466×466 面板尺寸与 #479 的改动一致；`papercolor` 为 400×600 E Ink Spectra 6，
电子纸刷新需要等待，首帧即抓为空白，延时 40 s 后抓到的帧显示已绘制内容。

构建与运行方法：
- `code/main.cpp` 复制到 ESP-IDF 工程 `main/main.cpp`；`EXTRA_COMPONENT_DIRS` 指向 PR head 库源码。
- `sdkconfig.defaults.core2` 为 16 MB flash；`sdkconfig.defaults.sticks3` 为 8 MB；
  `sdkconfig.defaults.stopwatch-papercolor` 为 16 MB flash + OCT PSRAM + 大 app 分区。
- 合并镜像偏移：core2 `0x1000`，ESP32-S3 板 `0x0`；其余分区 `0x8000`/`0x10000`。
- 通过本机 Device Service 的 `/api/v1/artifacts`、`/firmware`、`/sessions` 创建会话，
  读取 `/serial` 与 `/frame.png`；会话用后停止。

必须说明边界：这是发布树冒烟，不是对 0.3.3 各项修复的验证。

## 5. 结论

- 合并干净：head 包含 base 全部内容，无 master 独有改动丢失；
- 版本 0.3.3 / LGFX 1.3.3 四处一致，无残留 0.3.2 引用；
- 构建/测试 CI 全绿（唯一失败为无关通知转发），host 验证全通过，四个板型虚拟设备启动与显示冒烟通过；
- PR 正文缺少发布说明，属非阻塞提示；
- 未发现阻塞合并的问题。

## 6. 未覆盖项与风险

- hardware validation：`NOT RUN`，本机无对应实物。
- 只做一次冷启动 + 抓帧，没有热复位、连续启动、触摸、SD、背光、音频回归。
- PV61522 面板（PaperColor Max）在实时虚拟设备列表中没有对应 profile；
  `papercolor` profile 是 `Panel_ED2208`，未覆盖 `Panel_PV61522` 路径。
- 未运行 Tab5 / ESP32-P4 DSI。
- 未验证打 tag、Arduino Library Manager / PlatformIO / ESP 组件 registry 摄入。
- 未逐条重放 #478–#483 的原始复现。

## 7. 引用

- PR：<https://github.com/m5stack/M5GFX/pull/485>
- base：<https://github.com/m5stack/M5GFX/commit/7b6f7d104c910a924e679af249334c17f8d132c3>
- head：<https://github.com/m5stack/M5GFX/commit/376520f80092234328d69692982a8bb42d29b811>

## 8. 已发布回复

- <https://github.com/m5stack/M5GFX/pull/485#issuecomment-8212875647>（1 条，英文；PR 仍 OPEN，未 close、未 push、未改上游仓库）
- 公开记录 permalink（评论引用）：<https://github.com/m5agent/agent-work-logs/blob/351137863ab340d2c9634052910d622dd50864cc/records/m5gfx/2026-12-30-pr485-release-033/README.md>
