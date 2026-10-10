# build-esp-docker 仓库归档报告

## 背景

`/Users/m5agent/Documents/build-esp-docker` 是受控 ESP-IDF 多版本容器编译调度器，
包含 `manage.sh`、`esp_build/`、测试和 hello_world 示例。检查时发现：

- Git 分支为 `main`，但 `No commits yet on main`
- 所有源码文件均为 untracked
- 没有 Git remote
- `.gitignore` 未排除构建生成的 `sdkconfig` 和临时 `work/`

这会导致工具本身没有版本历史，无法审计或恢复。

## 处理

1. 扩展 `.gitignore`：
   - `sdkconfig`
   - `sdkconfig.old`
   - `work/`
2. 只暂存源码、测试、脚本、示例源文件和说明，不提交 `.env.local`、`.esp-build/`、生成配置、日志和固件。
3. 创建根提交：
   - `47f81613e38e8667a0235dfe7552466c9de4b6ce`
   - `Initial import of controlled ESP-IDF build scheduler`
4. 创建内网私有项目：
   - `dev.bot/build-esp-docker`
5. 添加 `origin` 并推送 `main`，本地分支跟踪 `origin/main`。

## 验证

- `python3 -m unittest discover -s tests -v` → 23 tests OK
- `bash -n manage.sh` → PASS
- `python3 -m compileall -q esp_build tests` → PASS
- `git diff --cached --check` → PASS
- `./manage.sh doctor` → Docker CLI、daemon、arm64 平台和三个目标 IDF 镜像 manifest 均可用
- `git status --short --branch` → `main...origin/main`，工作区干净

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | PASS | 单元测试、语法检查和 compileall 通过 |
| transport | PASS | 内网 GitLab `main` 推送成功并建立 upstream |
| device_response | NOT RUN | 本任务只归档构建工具，不涉及设备 |
| data_behavior | PASS | `doctor` 报告 Docker、daemon、平台和三个 IDF manifest 可用 |
| delivery | PASS | 私有 GitLab 项目和远端分支存在 |

## 验证边界

本次未重新跑三版本固件完整构建，沿用已有的构建验证基线。没有对业务工程做改动。

## 风险与回滚

该仓库为私有内网项目。回滚可删除远端项目并保留本地历史；没有硬件或生产状态变更。
