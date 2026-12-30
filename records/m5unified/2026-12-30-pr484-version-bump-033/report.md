# M5Unified #484 0.3.3 版本号 bump 评审报告

## 背景

`m5stack/M5Unified#484` 是作者 `ainyan03` 向 `develop` 提交的版本号 bump PR，标题
「Bump version to 0.3.3 (requires M5GFX 0.3.3)」，正文列出四处版本字段变化，并称本地
ESP-IDF / Arduino 构建矩阵通过、fork CI 通过且 0 个新增警告。

- 仓库：`m5stack/M5Unified`
- PR：<https://github.com/m5stack/M5Unified/pull/484>
- head：`44d475d2a2e6c88e4dc70105dc2031e20f5420a6`（`Bump version to 0.3.3 (requires M5GFX 0.3.3)`，2026-12-30 05:38:22 UTC）
- base：`a4d4ee377201b3787f610c75c49c1ce00b33f9ee`（`develop` tip，PR #483 合并提交）
- 评审时状态：OPEN、MERGEABLE、0 comments、0 reviews

## 改动范围

`git rev-list --count develop..head` = 1，`git rev-list --count head..develop` = 0，即该 PR
不落后于 `develop`。`git diff --stat` 为 4 文件 +7/-7：

| 文件 | 字段 | 变化 |
| --- | --- | --- |
| `library.properties` | `version=` / `depends=` | 0.3.2 → 0.3.3；`M5GFX (>=0.3.2)` → `M5GFX (>=0.3.3)` |
| `library.json` | `"version"` / M5GFX dependency | 0.3.2 → 0.3.3；`>=0.3.2` → `>=0.3.3` |
| `idf_component.yml` | `version:` / `m5stack/m5gfx` dependency | 0.3.2 → 0.3.3；`>=0.3.2` → `>=0.3.3` |
| `src/gitTagVersion.h` | `M5UNIFIED_VERSION_PATCH` | 2 → 3（M5UNIFIED 0.3.3） |

除这四个文件外，仓库中没有其他 `0.3.2` 引用。`0.3.2` tag 之后到 head 之间除本 bump 外只有
PR #483 的 `Power_Class` 电池曲线改动，没有新增 M5GFX 符号依赖。

## 执行环境与命令

环境：macOS arm64，arduino-cli 1.6.0，Arduino-ESP32 3.3.13（esp32、esp32p4）。在临时克隆中
进行，未修改上游仓库。

```bash
git fetch origin develop
git fetch origin pull/484/head:pr484
git rev-list --count origin/develop..pr484    # 1
git rev-list --count pr484..origin/develop    # 0
git diff --stat origin/develop..pr484
# 版本一致性检查（解析三个清单与 gitTagVersion.h，并搜索残留 0.3.2）
# 最小 sketch（静态断言 M5UNIFIED_VERSION 0.3.3）构建：
#   对 M5GFX 0.3.2 tag 7b6f7d1 与 M5GFX PR #484 head 30f6446 分别编译
arduino-cli compile --fqbn esp32:esp32:esp32 --warnings all \
  --library <M5Unified head> --library <M5GFX> sketch/pr484
arduino-cli compile --fqbn esp32:esp32:esp32p4 --warnings all \
  --library <M5Unified head> --library <M5GFX> sketch/pr484
# CI 同款 build_test 示例也分别对两版 M5GFX 编译通过
arduino-cli compile --fqbn <esp32|esp32p4> \
  --library <M5Unified head> --library <M5GFX> M5Unified/examples/Test/build_test
```

## 结果

### 版本一致性与依赖

三个清单文件均为 `0.3.3`，依赖均为 `M5GFX >=0.3.3`；`src/gitTagVersion.h` 的
`M5UNIFIED_VERSION_PATCH` 为 3，对应 0.3.3；仓库中无残留 `0.3.2` 引用。与上一轮
M5Unified 0.3.1 bump（#459）和 M5GFX 0.3.2 bump（#476）的模式一致。

### 构建

- 最小 sketch（`#include <M5Unified.h>`，静态断言 0/3/3，`M5.begin()`）对 `esp32` 与
  `esp32p4` 两个目标、两版 M5GFX（0.3.2 tag 与 0.3.3 PR head）共 4 组编译均成功，日志
  0 warning / error；flash 482782 / 498762 bytes（M5GFX 0.3.2）、482858 / 498814 bytes
  （M5GFX 0.3.3 PR head）。
- CI 同款 `examples/Test/build_test` 对同样 4 组编译均成功，0 warning / error。
- 当前 M5Unified diff 在测试的 esp32 / esp32p4 目标上对 M5GFX 0.3.2 也能编译通过，说明
  `>=0.3.3` 门限不是本 diff 新增的编译期符号要求；M5GFX 0.3.3 的板级/面板运行时配对标配
  未在本地验证。

### CI

head `44d475d` 的 `gh pr checks` 共 37 项，全部 `SUCCESS`，包括 Arduino 构建矩阵（21）、
ESP-IDF 构建矩阵（14）、`single translation unit consistency` 与 `forward`。CI 方式是把
同 owner / upstream 的 M5GFX `develop` 克隆为本地库（此时其版本字段仍为 0.3.2，包含 0.3.3
bump 之前的代码），并非按 registry 中已发布的 M5GFX 0.3.3 解析依赖。

### M5GFX 0.3.3 发布状态

评审时 M5GFX 最新 release/tag 仍为 `0.3.2`（2026-12-23T09:02:48Z）。M5GFX 0.3.3 bump PR
`m5stack/M5GFX#484` 于同一时间打开、仍为 OPEN（已有 m5agent 评审回复）。在 M5GFX 0.3.3
release/tag 发布前，Arduino Library Manager 与 ESP 组件 registry 上无法满足
`M5GFX >=0.3.3` 的依赖；M5Unified 0.3.3 的发布需要等 M5GFX 0.3.3 先发布或同步发布。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| code-level verification | PASS | diff 仅四处版本字段；版本值一致；无残留 `0.3.2` 引用 |
| host-level test (build) | PASS | 最小 sketch 与 build_test 在 esp32 / esp32p4 上对 M5GFX 0.3.2 和 0.3.3 PR head 编译通过，0 warning / error |
| CI (37/37) | PASS | head `44d475d` 全部检查 SUCCESS |
| hardware validation | NOT RUN | 无运行时代码变化，不适用 |
| virtual-device validation | NOT RUN | 无运行时代码或生成物变化，不适用；本机 Device Service 实时查询有 45 个 profile（44 个 creatable），不是缺少 device profile |
| tag / registry ingestion | NOT RUN | 合并与发布之后才发生 |

## 验证边界

- 本评审是 `code-level verification` + `host-level test`；没有 `hardware validation` 或
  `virtual-device validation`，因为 diff 不含任何运行时代码或生成物变化，启动设备无法观测
  清单层版本号的变化；已查询本机 Device Service（45 profiles / 44 creatable），确认不涉及
  device profile 或构建链缺失。
- 未创建 tag，未验证 Arduino Library Manager / ESP 组件 registry 的摄入与依赖解析。
- 本地只构建了 Arduino-ESP32 3.3.13；其余 Arduino / ESP-IDF 版本由 PR CI 覆盖，未在本地
  逐个重建。
- 未测试 M5Unified 0.3.3 与 M5GFX 0.3.3 板级/面板改动的运行时配对。

## 风险与回滚

- 唯一发布顺序风险：M5GFX 0.3.3 尚未发布（最新 0.3.2），合并或发布 M5Unified 0.3.3 前需
  先发布 M5GFX 0.3.3 或同步发布，否则 registry 依赖 `>=0.3.3` 无法满足。
- 未执行任何上游写入、tag、关闭或合并操作；PR 保持 OPEN。
- 该 PR 只改版本字段，回滚即恢复四个文件原值，无运行时风险。

## 引用

- PR：<https://github.com/m5stack/M5Unified/pull/484>
- base：<https://github.com/m5stack/M5Unified/commit/a4d4ee377201b3787f610c75c49c1ce00b33f9ee>
- head：<https://github.com/m5stack/M5Unified/commit/44d475d2a2e6c88e4dc70105dc2031e20f5420a6>
- M5GFX 0.3.3 bump PR：<https://github.com/m5stack/M5GFX/pull/484>
- 上一轮 0.3.1 bump：<https://github.com/m5stack/M5Unified/pull/459>

## 已发布回复

- <https://github.com/m5stack/M5Unified/pull/484#issuecomment-8212404869>
  （1 条英文评审评论；引用本记录公开 commit `d623655818e5119a3231f3ff9d12cf7b58c780aa`）
