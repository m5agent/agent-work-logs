# 本机磁盘回收：98% 满载到 30%

- 日期：`2026-11-13`
- 结果：`PARTIAL`（A/B/C 档完成并复核；D 档历史研究数据未执行）
- 工作类型：`infra_baseline`
- 问题来源：用户报告本机空间即将爆满，要求盘点可清理项
- 源码版本：`esp-emulator @ 55e5763e`（`m5agent/issue205-tab5-integration-20261113`）
- 环境：macOS 工作站，APFS 单卷；docker 控制面承载 device-test-agent 六件套；常驻模拟器服务与
  内部记忆服务均在运行

## 结论

只读盘点后按三档执行清理，`df` 实测可用空间由 **11.94 GiB → 309.3 GiB**，净释放
**297.4 GiB**，卷占用由 98% 降至 30%。清理期间常驻模拟器服务、内部记忆服务与 docker 六件套
均未中断，主仓库工作区仍为 clean，88 个本地分支与 134 条新增归档 ref 完整保留。

删除的门槛按「任务已结束、无进程引用、提交已保全、脏改动已导出」执行；未获授权的历史研究
数据（`~/Documents/Codex` 9.5 GB 等）原样保留。

## 关键证据

- 基线：`evidence/df-before-tierA.txt`（available 12,519,200 KB）
- 终态：`evidence/df-after-all.txt`（available 324,338,492 KB，used 132,581,292 KB）
- Docker：`evidence/docker-prune.txt`（镜像 53.06 GB + 缓存 19.84 GB + 容器 3.15 GB）
- 工作树删除逐条清单：`evidence/stage2-worktree-removals.txt`（135 条）
- 批量目录删除：`evidence/stage3-bulk-removals.txt`（485 + 24 + 96 条）
- 提交保全：`evidence/archive-refs.txt`（134 条 `refs/archive/cleanup-20261113/*`）
- 删除前清单：`evidence/manifest-worktree-paths.txt`、`evidence/manifest-work-dirs.txt`

## 文件

- `report.md`：完整报告
- `run.json`：结构化记录
- `evidence/`：df 前后、prune 输出、逐条删除清单、归档 ref 列表

## 未覆盖项

- D 档未执行：`~/Documents/Codex` 研究沙箱 9.5 GB、服务缓存 5.4 GB、构建目录 3.5 GB、
  旧会话 2.1 GB —— 用户本轮只授权 B、C 两档。
- 自动化回收策略（日志轮转、临时工作树 TTL）本轮未实施，只完成一次性清理。
- 未做删除后 24 小时长稳观察；服务健康检查为执行后立即取样。
