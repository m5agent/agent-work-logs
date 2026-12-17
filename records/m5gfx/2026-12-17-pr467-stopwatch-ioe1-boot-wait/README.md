# M5GFX #467 StopWatch 冷启动 IOE1 等待超时修复复核

- 日期：`2026-12-17`
- 结果：`PARTIAL`（PR 差异、host 边界测试与虚拟设备回归通过；冷启动 >500 ms 时序依赖作者实机数据，本机 `NOT RUN`）
- 工作类型：`pr_review`
- 问题来源：https://github.com/m5stack/M5GFX/pull/467（作者 `ainyan03`，英文，OPEN，复核前 0 条评论）
- 源码版本：PR head `m5stack/M5GFX @ c09892f9f69d0ead993fc88539aa5f696cadaadf`，base develop `fcb8c9705f3dde43584fa2d071e2e93cf5cd801f`
- 环境：macOS arm64；ESP-IDF v6.1（target esp32s3，16 MB flash，8 MB octal PSRAM）；本机 Device Service 的 `stopwatch` 与 `papermono` profile（`esp32sim`，M5PM1 + M5IOE1 模型）

## 结论

改动与 issue #466 的源码诊断一致：把 StopWatch 与 PaperMono 的 M5IOE1 就绪等待从 500 ms
统一提高到 2000 ms，并同步更新 host 边界用例。`i2c_wait_ready` 仍在首次 ACK 时立即结束，
因此正常上电路径不增加耗时；对始终不应答的 IOE1，StopWatch 最多多等 1.5 s，PaperMono 在
带待定 refinement 的重试路径上最多 5 次尝试。未发现阻塞问题。

## 关键证据

- 源码：`src/board_detect/m5/pmic_ops.hpp:94-102,168-172` 新增共享常量 `ioe1_boot_timeout_ms = 2000`；
  `test/board_detect/ops_host.cpp:503-531` 断言 `limit >= 1000` 并覆盖 0/230/700/limit-1/limit/limit+1 ms 边界。
- host 测试：PR 树 `sh test/board_detect/run.sh` → `C++ test programs: 34 passed`（`evidence/host-tests-pr.txt`）。
- 虚拟设备回归：同一最小 IDF 固件分别链接 PR head 与 develop，在 `stopwatch`、`papermono` 冷启动
  （`reset_reason=1`）运行；两版结果逐项相同：
  - `stopwatch`：`INIT_MS=467`、`board=30`、`468×468`、`DRAWN draw_ms=2`，首帧 `hello`；
  - `papermono`：`INIT_MS=1505`、`board=29`、`480×800`、`DRAWN draw_ms=2109`，首帧 `hello`。
- 固件 SHA256：PR `b14d42e3…a210f`，base `d09209df…7aba3`；会话与环境见 `evidence/environment.txt`。
- 作者实机数据（引用，未在本机复验）：两块 StopWatch 各 10 次冷启动，改前 0/20、改后 20/20
  设置面板电源/复位输出；作者未测试 PaperMono。

- GitHub 评论（英文，唯一一条）：https://github.com/m5stack/M5GFX/pull/467#issuecomment-7806250118
- 结论：未发现阻塞问题，PR 保持 OPEN，未关闭、未 push、未改上游仓库。

## 文件

- `report.md`：完整评审报告
- `run.json`：结构化记录
- `evidence/`：PR diff、源码摘录、host 测试输出、四份串口日志、首帧截图、环境与固件哈希
- `code/`：最小 ESP-IDF 探针与虚拟设备运行脚本

## 未覆盖项

- 实机冷启动 M5IOE1 时序（>500 ms 路径）`NOT RUN`：本机无 StopWatch/PaperMono 实机，引用作者自测数据。
- 虚拟设备无法复现超时：`stopwatch`/`papermono` profile 存在并已实跑，但 `esp32sim` 的 M5IOE1
  模型上电后立即 ACK，不建模上电就绪延迟；本记录的虚拟设备证据只覆盖正常上电路径无回归。
- IOE1 超过 2000 ms 或始终不应答时的启动耗时与告警行为未在实机验证；PaperMono 未做真实冷启动验证。
