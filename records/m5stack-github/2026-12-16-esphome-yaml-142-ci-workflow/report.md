# m5stack/esphome-yaml #142 CI 条件构建与手动发布复核报告

## 背景

- 来源：<https://github.com/m5stack/esphome-yaml/pull/142>（作者 `parker-int64`，OPEN，head
  `dab166ff9531427f8284f0e5d109c93a5d7167e9`，base `main` `b09b0d1e`）。
- PR 正文：新增手动 publish action；按 changed files 条件重编译/校验。
- 改动 4 个文件：新增 `.ci/scripts/discover_targets.sh`；改写 `.ci/scripts/firmware_ci.py`
  （依赖扫描与目标选择）；改写 `.github/workflows/firmware.yml`（diff 范围、schedule、publish
  条件、discover 调用）；删除 `configs/.gitignore`。

## 结论

- 整体逻辑成立：本地对 PR head 的 `firmware_ci.py` 在 15 个合成 diff 场景执行，本地 include、
  自引用 raw URL 资源、target 表条目编辑、全量重建路径与 smoke 路径选择均符合预期。
- 发现 1 个具体遗漏：`SMOKE_PATHS` 未包含新增的 `.ci/scripts/discover_targets.sh`；仅修改该脚本时
  两个目标集都选出 0 个目标（无任何构建/校验）。
- 行为策略变化需作者确认：手动 publish 开关替代 push 自动发布 draft release；schedule 由完整编译
  改为只校验 `esphome config`；顺带删除 `configs/.gitignore`。
- 本 PR 的 GitHub Actions run 因 fork PR 守卫整体 skipped，runner 行为 NOT RUN。

## 证据

### 代码位置（PR head）

- 依赖前缀与全文扫描：`.ci/scripts/firmware_ci.py:36-59`、`243-286`
- changed-file 选择与 smoke 回退：`.ci/scripts/firmware_ci.py:304-322`
- discover shell 封装与三点点 diff：`.ci/scripts/discover_targets.sh:1-23`、
  `.ci/scripts/firmware_ci.py:214-219`
- workflow diff 范围/base 选择：`.github/workflows/firmware.yml:81-102`
- fork PR 守卫：`.github/workflows/firmware.yml:61-63`
- schedule 只校验：`.github/workflows/firmware.yml:37-40`、`118`、`261`
- release 条件：`.github/workflows/firmware.yml:325-333`
- 删除 `configs/.gitignore`：diff 中 `configs/.gitignore` 8 行删除

### 本地执行

- 环境：macOS arm64，CPython 3.12.14，PR head `dab166f`，在临时 clone 中用合成提交构造 diff。
- 命令：`python3 .ci/scripts/firmware_ci.py discover --set firmware|examples --changed-from HEAD~1 --changed-to HEAD`；
  `bash .ci/scripts/discover_targets.sh`（设置 `SET`/`EVENT_NAME`/`BASE_SHA`/`HEAD_SHA`/`GITHUB_OUTPUT`）；
  `bash -n`、`py_compile`。
- 结果摘要：
  - `common/hosts/esp32-s3-idf.yaml` → examples 7 个；
  - `img/loading.eaf` → 2 个语音固件；`img/dial-v1-1-hmi/test-new.eaf` → dial HMI；
    `sound/tab5-startup-sfx.flac` / `img/splash/logo_tab.png` → tab5 HMI；
  - `common/atoms3r-voice-base-satellite.yaml` → 1 个固件；`examples/kit/dial-example.yaml` → 1 个示例；
  - `.ci/scripts/firmware_ci.py` / `.github/workflows/firmware.yml` → smoke 各 1 个；
  - `.ci/docker/Dockerfile` → 全量（firmware 17、examples 11）；
  - `.ci/scripts/discover_targets.sh` → firmware 0、examples 0（遗漏）；
  - target 表条目修改 → 1 个；仅注释修改 → 0 个；
  - `BASE_SHA=000...` → 全量 firmware 17；requested 配置 → 1 个。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | NOT RUN | 仅 CI 逻辑评审，未编译固件 |
| device_response | NOT RUN | 无运行时行为改动 |
| host_level_test | PASS | 本地执行 15 个合成 diff 场景与 shell 包装，结果符合预期；仅 `.ci/scripts/discover_targets.sh` 单独变更为 0 目标 |
| ci | NOT RUN | Actions run 49745785716 在 fork PR 上 skipped |

## 验证边界

- 未在 GitHub Actions runner 上运行；fork PR 被 `prepare` job 守卫跳过。
- 依赖扫描按仓库现有引用形式测试；新增非常规引用形式（如无扩展名 include、非 `./`/`../` 开头的
  external component `path:`）不在本轮覆盖内。
- 未验证 release job 上传与 draft 更新流程，仅静态阅读条件表达式。

## 风险与回滚

只读复核，未修改 PR 或上游仓库。合入后的 CI 策略变化（手动 publish、schedule 只校验）可通过
workflow 条件回退；`discover_targets.sh` 加入 `SMOKE_PATHS` 为一行改动。无不可逆操作。
