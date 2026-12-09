# PR #440 独立复核

2026-12-09 在隔离 worktree 对照基线 `c97c5f945aa59754ac70ae7306dec18e05dbce49`，
复核最终提交 `b776e4f7fa195db8caff88a53d2543c5fb85ae2b`。[PR #440](https://github.com/m5agent/m5stack-esp-emulator/pull/440)

- RUNTIME-07/08/09 和 CORE2-02 的退役记录保留原始 FAIL 与复现入口。ADV 在 esp32sim 的新 Worker 结果未覆盖原硬复位场景。
- UI-04 的 ADV 托管输入、TAB5-01 的 DSI RX FIFO 和 C6 无线缺口继续在 esp32sim 排期。UI-04 和 Tab5 的旧条件仍可按原始运行记录查阅。
- 复核补充 StickS3 PM1 IAP、USB CDC 和 monitor 的独立验收，跟踪 98TAB5 和 M5TabOS 原版板型路径，并保留托管逐板启动性能及长稳验收。更新了生成快照。
- 截至最终提交，未变更 AGENTS 文件、验证证据台账和原始证据目录。新增文本经隐私扫描，无私网端点或凭据。

macOS arm64 使用 Python 3.12.14、Pillow、littlefs-python 0.19.0 与 Node 22.23.5。
首次文档检查使用系统 Python，缺少 Pillow 导致测试发现与快照检查失败。独立环境安装 CI 依赖后复验通过。
作者在 Node 26 发现的四个浏览器合约失败，已在 Node 22 的三个 unittest 方法独立复验通过。

来宾、真机与部署均为 `NOT RUN`，本轮范围为文档和平台合约。

51 项文档契约通过。渲染 15 页 Markdown，检查 21 个新增相对链接，其中 12 个带锚点。
快照、运行覆盖、外设目录、QEMU 档案、`git diff --check` 和 PR 范围均通过。
本地全量任务在等待共享锁时取消，全量平台测试由最终提交的 GitHub Actions 执行并通过。
[PR CI](https://github.com/m5agent/m5stack-esp-emulator/actions/runs/48266292487) · [Push CI](https://github.com/m5agent/m5stack-esp-emulator/actions/runs/48266275267)

PR 以 merge commit `f48b59aef6d81380a7b7f20f2aca4cc4f8f86520` 合入 main。GitHub 回读确认合并分支已删除。
[合并提交](https://github.com/m5agent/m5stack-esp-emulator/commit/f48b59aef6d81380a7b7f20f2aca4cc4f8f86520)

[结构化记录与复现命令](run.json)
