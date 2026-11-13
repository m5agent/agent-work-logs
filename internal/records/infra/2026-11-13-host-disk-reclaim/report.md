# 本机磁盘回收执行报告（2026-11-13）

## 1. 背景与目标

用户报告本机磁盘即将写满并要求盘点可清理项。清理前状态：

| 指标 | 数值 |
| --- | --- |
| 卷总容量 | 460 GiB（`/dev/disk3s5`，APFS 单容器） |
| 已用 | 424.2 GiB |
| 可用 | 11.94 GiB |
| 占用率 | 98% |

目标：在不影响源码、运行中服务、当前构建与独有证据的前提下回收空间，并给出分档的可清理清单。

## 2. 盘点方法与判据

1. `df -k` 取基线，`du -sh -x` 逐层下钻定位数量级最大的目录；`du` 只用于排序，**释放量一律以
   `df` 前后差值计**（APFS 克隆与硬链接会让 `du` 重复计数）。
2. 对 `esp-emulator` 主仓库执行 `git worktree list`，得到 137 条工作树，逐条采集体积、
   `status --porcelain` 脏文件数与 `rev-list --count HEAD --not --remotes` 未推送提交数。
3. 用进程列表（`ps -Ao command`）逐个核对候选目录是否被运行中服务、调试中的 QEMU、常驻
   模拟器或服务 state-dir 引用；命中者整项跳过。
4. 用 `find -newermt` 取二级目录最近活动时间，区分「今日在飞」与「已结案」。
5. 删除门槛：任务已结束、无进程引用、提交已保全、脏改动已导出。

## 3. 清理结果

### 3.1 总量

| 时点 | 可用（`df -k`，KB） | 可用（GiB） |
| --- | --- | --- |
| 清理前 | 12,519,200 | 11.94 |
| 清理后 | 324,338,492 | 309.3 |
| **净释放** | **311,819,292** | **297.4** |

### 3.2 A 档：无风险缓存与日志（`evidence/tier-a.txt`）

| 对象 | 处理 | 体积 |
| --- | --- | --- |
| 固件烧录中心 `stderr.log` | 截断（进程持有 fd，需保留 inode） | 2,915 MB |
| 固件烧录中心 `stdout.log` | 截断 | 879 MB |
| `~/.cache/uv` | 删除（可重下的依赖缓存） | 3,464 MB |
| `~/Library/Caches/pip`、`Homebrew` | 删除 | 103 MB |

该档实测净释放 4.9 GiB（小于 `du` 合计 7.3 GB，差额为并发写入与 `du` 重复计数）。

### 3.3 B 档：Docker 可回收对象（`evidence/docker-prune.txt`）

| 对象 | 回收 |
| --- | --- |
| 未被容器引用的镜像（29 → 6） | 53.06 GB |
| 构建缓存 | 19.84 GB |
| 已停止容器 | 3.15 GB |
| **合计** | **76.05 GB** |

运行中的 `device-test-agent` 六件套（web/api/postgres/redis/worker/model-gateway）未受影响，
执行后 `docker ps` 仍为 6 个 Up。

### 3.4 C 档：已结案实验树（`evidence/stage2-*`、`stage3-*`）

| 位置 | 对象 | 删除 | 释放（`du` 估算） |
| --- | --- | --- | --- |
| 各注册工作树 | `git worktree list` 中 137 条里的 135 条 | 135 | ~116 GB |
| `.work/` 结案目录 | 485 个子目录（>11-13 00:00 无写入） | 485 | 82,792 MB |
| `~/.codex/worktrees/` | 24 个目录 | 24 | 849 MB |
| `/private/tmp` | 96 个 ≥20 MB 的陈旧条目 | 96 | 23,533 MB |

**提交保全**：工作树与主仓库共用 `.git` 对象库，删除检出目录不会丢提交。为消除「分离 HEAD
的提交变为不可达」这一类风险，删除前对每个工作树执行
`git update-ref refs/archive/cleanup-20261113/<path-slug> HEAD`，共 134 条
（`evidence/archive-refs.txt`）。88 个本地分支未改动。

**脏改动保全**：16 个源工作树有未提交改动，删除前导出
`git status --porcelain`、`git diff HEAD --binary` 与未跟踪文件清单到
`~/Documents/cleanup-archive-20261113/patches/`（1.6 MB）。

**保留项**：

- `esp-emulator` 主工作树（`55e5763e`，4 个未推送提交，工作区 clean）；
- `.work/resident-update-20261113`：常驻模拟器服务进程的代码目录；
- `~/.codex/worktrees/skill-service-contract/esp-emulator`（635 MB）：该服务的 `--state-dir`；
- `.work/goals`（27 GB）：当前在飞的 goal 战役，进程持续写入；
- 11-13 当日写入过的 47 个 `.work` 子目录。

## 4. 执行后核验

| 检查 | 结果 |
| --- | --- |
| 主仓库工作区 | `git status --porcelain` 0 行 |
| 分支数 | 88（未变） |
| 归档 ref | 134 条，全部解析成功 |
| 工作树 | 2 条（主工作树 + 服务 state-dir） |
| 常驻模拟器服务 | 进程存活，HTTP `200` |
| 内部记忆服务 | HTTP `302`（正常重定向） |
| Docker | 6 个容器 Up 11 天，未重启 |
| 目录体积 | `esp-emulator` 154 → 51 GB；`~/Documents/ChatGPT` 168 → 52 GB；`/private/tmp` 61 GB → 283 MB；`~/.codex/worktrees` 42 → 0.6 GB |

## 5. 根因与遗留风险

**已定位的持续增长源**：固件烧录中心的 `stderr.log` 没有轮转，自 9-15 累积到 2.9 GB，实测增长
约 1.4 KB/s（≈120 MB/天）。本轮只做截断，**未修根因**。

**结构性风险**：`git worktree` 检出一次 250 MB～20 GB，实验结束不回收，单次战役即可涨到
150 GB 量级；本机无任何 TTL 或配额约束。

**未执行**：

- D 档（历史研究数据 `~/Documents/Codex` 9.5 GB、服务缓存 5.4 GB、uiflow 构建目录 3.5 GB、
  旧会话 2.1 GB）—— 未获授权；
- 日志轮转与临时工作树 TTL 的自动化实施；
- 删除后 24 小时长稳观察。

## 6. 回滚方式

- 提交：`git worktree add <path> <branch|refs/archive/cleanup-20261113/<slug>>` 可还原任意被删检出。
- 脏改动：`~/Documents/cleanup-archive-20261113/patches/*.patch` 可 `git apply` 回放。
- 镜像与构建缓存：可重新 `docker build` / `docker pull` 获得，代价是时间。
- 日志：截断不可恢复，历史内容无备份（属预期消耗品）。
