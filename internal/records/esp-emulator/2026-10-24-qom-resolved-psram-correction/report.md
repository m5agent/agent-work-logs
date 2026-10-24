# Core2 CLI 与 QOM-Resolved PSRAM 口径纠正报告

## 纠正记录

内部记录 `41f9eaf` 把 native-controller CLI `-m 0` 等同于
`effective_psram_mib=0`。当前运行中 QOM 证明 m5core2 machine 保留 4 MiB
默认 memory 和 PSRAM region。该旧口径已由本记录及源码 commit
`b2742b6` 取代。

## 实现

- `qemu_runtime_memory()` 新增 device-aware QOM-effective 解析；
- evidence 同时输出 requested、CLI requested、effective、effective source
  和 policy；
- Core2 native profile 使用 `validated-m5core2-qom` 的 4 MiB effective value；
- `runtime_psram_mismatch()` 使用 effective 值，不再使用 CLI 0；
- Device Service API、OpenAPI 和 FirmwareManifest 文档同步纠正。

## 验证

- 同一 running session 的 QOM snapshot；
- 定向 Device Service 84 tests；
- 完整平台套件 333/333；
- Ruff、compileall、YAML、project snapshot 和 `git diff --check`；
- GitHub Actions run 40097165745 两个 job PASS。

## 边界

该结果证明当前 QEMU machine 配置，不证明物理 Core2 的 8 MiB PSRAM 容量、
cache line、访问延迟、带宽或稳定性。物理等价仍需真机或权威时序模型。

## Follow-up execution

follow-up commit `7d069594bd93d7a7d6165420f111f184eee95d0e` 将
`runtime_memory` 加入普通 session snapshot，而不只在 unified network
evidence 中可见。`runtime=network` 保持 `null`。focused Device Service
84 tests、OpenAPI YAML parse、Ruff 和 compile 均通过；follow-up GitHub
Actions run `40097463171` 两个 job PASS。
