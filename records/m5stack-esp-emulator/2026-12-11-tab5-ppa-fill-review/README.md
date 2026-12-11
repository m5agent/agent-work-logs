# Tab5 PPA 填充修复的独立评审与合并

- 日期：`2026-12-11`
- 结果：`PASS`
- 工作类型：`pr_review`
- 问题来源：https://github.com/m5agent/esp32sim/pull/64 · https://github.com/m5agent/m5stack-esp-emulator/pull/461
- 源码版本：`m5agent/esp32sim @ 67156ebf`（评审头 `ad47a529`）、`m5agent/m5stack-esp-emulator @ <平台合并 SHA>`（评审头 `7f536b4c`，复钉提交 `5b53e9dd`）
- 环境：macOS ARM64、Rust 1.100.1、Node 22、ESP-IDF v5.5.5；独立 Device Service 实例（自有状态目录、控制令牌、端口）；`m5stack-tab5-auto`

## 结论

esp32sim #64 把 P4 PPA 的固定像素填充按 `BLEND_TX_CM` 打包，与 ESP-IDF 的
硬件测试和 `ppa_transform` golden 一致；平台 #461 复钉运行时并记录验证。评审在自有
实例重新构建运行时、重跑两款原版固件、重建 ECO5 探针并重跑七组填充，全部通过；
固件与运行时的串口、帧、停机清理均已核对。原基线失败保留在记录中。

评审只做了三处不改变模型语义的收口：合并后复钉 `67156ebf`、在证据 JSON 增加
`review_replay`、在台账补一段合并后复跑说明。没有发现需要改模型代码的问题。

## 关键证据

- 基线对照：esp32sim `505246cf`（P4 可执行 `d369d0da…`）在同一 M5TabOS 0.9.2
  上复现 `preenchimento por PPA escreveu 0c18 em vez de 0863` 并回退 CPU 清屏。
- 评审头 `ad47a529`（P4 可执行 `f4e2276e…`）：自检记录
  `limpeza de tela por hardware (PPA) testada e funcionando`，15.860 秒到离线主页，
  `Ajustes` 往返主页同像素；UIFlow2 v2.5.5 启动菜单 PNG `10513bfc…` 与基线一致。
- 合并运行时 `67156ebf`（P4 可执行 `dddfffa1…`）：同一两轮复跑通过（主页 16.236 秒，
  启动菜单 `10513bfc…`），0 次复位，`purge=0&retain_flash=0` 停机后租约清零。
- ECO5 探针：按归档源码用 ESP-IDF v5.5.5 重建（`ae003e53…`），`PPA_PROBE_PASS`，
  七组填充分别为 `6308`、`80fe`、`33221180`、`332211`、`a1`、`a1`、`55ffaaff`。
- 闸门：`cargo test --release --workspace` 2258 通过 / 0 失败 / 119 忽略；
  两个 Clippy 闸门通过；平台 2694 项 + 11 跳过通过；Node 契约通过；四个生成/目录
  校验与 `check_pr_scope` 通过。

## 文件

- `report.md`：完整报告（逐项发现、测试命令、证据与边界）
- `run.json`：结构化记录
- `evidence/`：会话回执摘要（固件、运行时、串口标记、帧哈希、清理状态）

## 未覆盖项

- 物理 Tab5、原版 Tab5 浏览器 WASM、完整外设矩阵：`NOT RUN`。
- esp32sim 的 `--include-ignored` 固件级黄金用例与 WASM 演示冒烟：`NOT RUN`
  （本机无 `web/wasm/fw` 演示固件资产，需 `tools/fetch-demo-assets.sh`）。
- 合并时公共 `main` 的 SVC-04 变更不涉及 PPA 数据面；本次复跑使用 PR 头平台的
  锁复钉状态，未在合入 SVC-04 的分支上再跑一次来宾。
