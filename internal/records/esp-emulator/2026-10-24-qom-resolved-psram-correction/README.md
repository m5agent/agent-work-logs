# Core2 CLI 与 QOM-Resolved PSRAM 口径纠正

- 日期：`2026-10-24`
- 结果：`PASS`
- 工作类型：`code_change`
- 源码版本：`m5agent/m5stack-esp-emulator @ b2742b634c1c4337deebada00c2f584f14f1a5c5`
- 基线版本：`636db3aacb26410736e4ac41828b51a78ba3dd2d`
- 环境：macOS Apple Silicon；Python 3；当前 artifact-bound Core2 soak

## 结论

前一条 runtime PSRAM preflight 记录假定 `core2-native-hci` 的 `-m 0`
代表有效 PSRAM 为 0。当前运行中的 QOM 证明该假设错误：

- QEMU CLI：`-m 0`；
- QOM `memory.size`：`4194304`；
- QOM `has_psram`：`true`；
- QOM region：`/machine/soc/dport/psram[0]`。

因此代码与文档已改为同时记录 `cli_requested_psram_mib=0` 和
`effective_psram_mib=4`，并标记 effective source 为
`validated-m5core2-qom`。manifest PSRAM capability 预检也改按有效 4 MiB
判断：8 MiB requirement 仍拒绝，4 MiB requirement 可匹配当前 QEMU 模型。

## 关键证据

- session `ce28ae0117914a3a84b448a79b12046c`
- QOM snapshot `d438fd1b69da4dce94b0415f6dc02a5c`
- QOM snapshot SHA256
  `0d8ca2b8c744874a1e2aa36130a2e59323b774c223f5f96b1ad797be54382e6d`
- 平台测试 `333/333 PASS`
- GitHub Actions run `40097165745`：两个 job PASS
- follow-up commit `7d06959` 将同一 memory policy 暴露到普通 session snapshot
- follow-up GitHub Actions run `40097463171`：两个 job PASS
- 物理 8 MiB PSRAM 和 cache timing：`NOT RUN`

## 文件

- `report.md`
- `run.json`
- `evidence/verification.summary.json`

## 未覆盖项

- 没有修改 `m5core2` 的 4 MiB machine memory 上限；
- 没有证明物理 cache/PSRAM timing；
- 没有验证 bit-exact controller/baseband、RF 或真机。
