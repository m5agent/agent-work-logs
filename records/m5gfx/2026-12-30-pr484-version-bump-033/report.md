# M5GFX #484 0.3.3 版本号 bump 评审报告

## 背景

`m5stack/M5GFX#484` 是作者 `ainyan03` 向 `develop` 提交的版本号 bump PR，标题
「Bump version to 0.3.3」，正文列出四处版本字段变化，并称 fork CI（Arduino Build、
ESP-IDF Build、SourceCheck）通过且 0 个新增警告。

- 仓库：`m5stack/M5GFX`
- PR：<https://github.com/m5stack/M5GFX/pull/484>
- head：`30f6446db58348d1cc455fd2cf1d00d43891502a`（`Bump version to 0.3.3`，
  2026-12-30 05:38:22 UTC）
- base：`92e866988efe02515357a291c44a0a63ce81c372`（`develop` tip）
- 评审时状态：OPEN、MERGEABLE、0 comments、0 reviews

## 改动范围

`git rev-list --count develop..head` = 1，`git rev-list --count head..develop` = 0，
即该 PR 不落后于 `develop`。`git diff --stat` 为 4 文件 +4/-4：

| 文件 | 字段 | 变化 |
| --- | --- | --- |
| `library.properties` | `version=` | 0.3.2 → 0.3.3 |
| `library.json` | `"version"` | 0.3.2 → 0.3.3 |
| `idf_component.yml` | `version:` | 0.3.2 → 0.3.3 |
| `src/lgfx/v1/gitTagVersion.h` | `LGFX_VERSION_PATCH` | 2 → 3（LOVYANGFX 1.3.3） |

除这四个文件外，仓库中没有其他 `0.3.2` 引用。

## 执行环境与命令

环境：macOS arm64，arduino-cli 1.6.0，Arduino-ESP32 3.3.13。在临时克隆中进行，未修改
上游仓库。

```bash
git fetch origin develop
git fetch origin pull/484/head:pr484
git rev-list --count origin/develop..pr484
git rev-list --count pr484..origin/develop
git diff --stat origin/develop..pr484
# 版本一致性检查（解析三个清单与 gitTagVersion.h）
# 最小 sketch 构建
arduino-cli compile --fqbn esp32:esp32:m5stack_core --library <M5GFX> --warnings all m5gfx484_sketch
```

最小 sketch 内容见 `code/m5gfx484_sketch.ino`：包含 `M5GFX.h`，以 `static_assert` 固定
`LGFX_VERSION_MAJOR/MINOR/PATCH = 1/3/3`，并在 `setup()` 调用 `display.begin()`。

## 结果

### 版本一致性

三个清单文件均为 `0.3.3`，`gitTagVersion.h` 的 major/minor 保持 1/3，patch 为 3，
对应 LGFX 1.3.3；与上一轮 0.3.2 bump（#476）的做法一致。

### 构建

`esp32:esp32:m5stack_core` 构建成功：

```
Sketch uses 419842 bytes (32%) of program storage space. Maximum is 1310720 bytes.
Global variables use 23768 bytes (7%) of dynamic memory, leaving 303912 bytes for local variables. Maximum is 327680 bytes.
```

构建日志 0 个 warning / error。

### CI

head `30f6446` 的 `gh pr checks` 共 38 项，全部 `SUCCESS`，包括 Arduino 构建矩阵（21）、
ESP-IDF 构建矩阵（15）、`translation unit consistency` 与 WeCom digest forward。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| code-level verification | PASS | diff 仅四处版本字段；版本值一致；无残留 `0.3.2` 引用 |
| host-level test (build) | PASS | 最小 sketch 在 `esp32:esp32:m5stack_core` 编译通过，0 warning / error |
| hardware validation | NOT RUN | 无运行时代码变化，不适用 |
| virtual-device validation | NOT RUN | 无运行时代码或生成物变化，不适用 |
| tag / registry ingestion | NOT RUN | 合并与发布之后才发生 |

## 验证边界

- 本评审是 `code-level verification` + `host-level test`；没有 `hardware validation` 或
  `virtual-device validation`，因为 diff 不含任何运行时代码或生成物变化，启动设备无法观测
  清单层版本号的变化。
- 未创建 tag，未验证 Arduino Library Manager / ESP 组件 registry 的摄入。
- 本地只构建了 Arduino-ESP32 3.3.13；其余版本由 PR CI 覆盖，未在本地逐个重建。

## 风险与回滚

- 未执行任何上游写入、tag、关闭或合并操作；PR 保持 OPEN。
- 该 PR 只改版本字段，回滚即恢复四个文件原值，无运行时风险。

## 引用

- PR：<https://github.com/m5stack/M5GFX/pull/484>
- base：<https://github.com/m5stack/M5GFX/commit/92e866988efe02515357a291c44a0a63ce81c372>
- head：<https://github.com/m5stack/M5GFX/commit/30f6446db58348d1cc455fd2cf1d00d43891502a>
- 上一轮 0.3.2 bump：<https://github.com/m5stack/M5GFX/pull/476>
