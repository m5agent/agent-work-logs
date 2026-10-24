# FirmwareManifest 与 QEMU Runtime PSRAM Capability 预检报告

## 背景

Core2 板级目录记录 8 MiB PSRAM，但 QEMU 普通 profile 最多配置 4 MiB 模型，
`core2-native-hci` / `core2-native-vhci` 当前使用 `-m 0`。此前 manifest
只按板级基础 profile 检查 PSRAM，可能让声明 8 MiB 需求的固件通过 import，
直到 guest 启动失败后被误分类为固件问题。

## 实现

- 新增 `qemu_runtime_memory()`，统一描述 requested/effective PSRAM、policy
  和 physical timing 的 `NOT RUN` 边界；
- 新增 `runtime_psram_mismatch()`，在 requirement 超过有效容量时生成结构化
  issue；
- session 创建时读取 manifest `target.psram_size`，按所选 QEMU profile
  重新执行预检；
- unified network evidence 的 `runtime.memory` 现在可直接审计；
- OpenAPI、Device Service API 与 FirmwareManifest 文档同步。

回归样例使用 Core2 manifest 声明 `8 MiB` PSRAM、profile
`core2-native-hci`，预期 `effective_psram_mib=0` 并在任何 QEMU 进程启动前
返回 `runtime_psram_mismatch`。

## 验证

- 本地平台套件：`333/333 PASS`；
- runtime coverage、peripheral catalog、QEMU profiles、project snapshot：
  PASS；
- Ruff `E9/F`、compileall、OpenAPI YAML parse 和 `git diff --check`：PASS；
- GitHub Actions run `40096838238`：`platform-contracts` 与
  `network-namespace-policy` PASS。

## 边界

- 该检查只对 manifest 已声明 PSRAM 的情况生效；
- merged/segmented 输入若没有 manifest，不做 PSRAM requirement 推断；
- effective memory 是 QEMU 配置，不是物理 PSRAM/cache 时序证明；
- 真机、RF 和所有设备型号 NOT RUN。

## 回滚

还原源码 commit `636db3aacb26410736e4ac41828b51a78ba3dd2d` 即可回滚；无
不可逆设备操作，无凭据、固件二进制或唯一设备标识入库。
