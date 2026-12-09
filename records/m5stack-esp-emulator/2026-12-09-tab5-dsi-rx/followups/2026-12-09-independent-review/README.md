# Tab5 DSI RX 独立评审

两次独立的 virtual-device validation 均通过。原版 Tab5 UIFlow2 v2.5.5
在断触摸的 ILI9881C 板型冷启动，取得字节一致的 720 × 1280 Offline 主页
和三次面板 ID 读回。两次均为 0 次来宾复位，证据在会话停机前采集。
[原候选证据](evidence/original-candidate-summary.json) ·
[修复后证据](evidence/repaired-candidate-summary.json)

P4 MMIO 回归复现了向只读 `INT_ST1` 做子字写入会清除挂起 IRQ 的问题。
修复跳过了隐式读取。修复后 P4 库 58 项、fork 全套 2,282 项和两套 Clippy
均通过。`cargo fmt --check` 在 fork 基线和两个候选上均报出既有格式差异。
[检查摘要](evidence/checks-summary.json) ·
[命令和复现](report.md)

[esp32sim #48](https://github.com/m5agent/esp32sim/pull/48) 已合入
`39bc75428d5c4fc614ba780c1c56406d4fc635cc`。合并提交的源码树与冷启动
复验的 `29f508e070d2d7cf1547fe2441bb6c8b5fd1923c` 完全一致。
[平台 #441](https://github.com/m5agent/m5stack-esp-emulator/pull/441) 更新
了锁文件，新增证据 15,025 字节。
[范围校验](evidence/platform-scope-summary.json)

平台已合入 `42629897e4df4354226d40bbc7f119642dfeb857`，锁文件中的 `ref` 和 `commit` 均指向 fork 的合并 SHA。
[平台合约检查](https://github.com/m5agent/m5stack-esp-emulator/actions/runs/48282497314/job/148228468574) ·
[网络策略检查](https://github.com/m5agent/m5stack-esp-emulator/actions/runs/48282489539/job/148228442232)

四个工作树和两条已合并的远端分支已清理。本轮 Cargo 目标目录已删除。
[结构化记录](run.json)
