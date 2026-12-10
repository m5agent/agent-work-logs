# m5stack/esphome-yaml#134 — Chore: dash naming compile check

- 日期：`2026-12-10`
- 结果：`PARTIAL`（PR 仍 OPEN；评审完成，未合并、未 push、未关闭）
- 工作类型：`pull-request-review`
- 条目来源：https://github.com/m5stack/esphome-yaml/pull/134
- 源码版本：`m5stack/esphome-yaml @ cd89a14df336a39189b486c86c262b09f816bf27`（PR head），base `main @ 7b4c505921b5d55ab624446254abaff835c0e364`
- 环境：macOS 26.5.1 / arm64 + Docker；容器内 `ghcr.io/esphome/esphome:2026.11.2@sha256:1898bdec…`；宿主机 CPython 3.13.15 跑仓库自带 CI 脚本。未接硬件，未使用虚拟设备（本 PR 只改命名与 CI，无运行时行为可供模拟器验证）。

## 结论

1. 重命名干净：14 处改名（11×R100、R098、R094、R065），全仓库旧路径引用 0 条；旧 `common/pm2_5-air-quality-kit-base.yaml`
   保留为 shim，新文件与旧文件逐字节相同，`dashboard_import` 旧 URL 不会断。
2. `discover --set examples|firmware` 的完整性校验与目标集分流都符合提交说明，本地实跑通过。
3. 8 个 `build = true` 示例在固定镜像上 `esphome config` 全部通过（8/8）。
4. 14 个 `build = false` 示例的禁用理由全部复现；但其中 **12 条是同一个可修问题**：
   2026.11.2 的 `github://` 简写不接受子路径，改成 `type: git` + `url` + `ref` + `path` 后三个探针
   均 `Configuration is valid!`。
5. 本 PR 的 Actions run 整体 skipped（fork PR 被 `prepare` 的 fork 守卫挡住），新增的
   `compile-check` job 从未真正执行。

## 关键证据

- `evidence/config-matrix.txt`：22 条示例的 `esphome config` 结果（8 PASS / 14 FAIL）。
- `evidence/disabled-reasons.txt`：14 条禁用示例各自的首个错误。
- `evidence/source-form-probe.txt`：把子路径 source 换成展开形式后的三次验证输出。
- `evidence/discover_examples.log`、`evidence/discover_firmware.log`、`evidence/routing.log`：
  目标集发现与 six-way 分流输出。
- `evidence/refscan.txt`：旧路径残留扫描（0 条）与 `!include` 目标检查。
- `evidence/renames.txt`：`git diff -M --name-status` 的重命名映射。
- `evidence/compile-atoms3u.txt`：单个示例的完整 `esphome compile` 记录。

## 文件

- `report.md`：完整报告（环境、命令、分流矩阵、限制）
- `run.json`：结构化记录
- `evidence/`：原始命令输出

## 未覆盖项

- 未对全部 8 个启用示例执行 `esphome compile`（只编译了 `examples/kit/atoms3u.yaml`，PASS，`atoms3u.bin` 1270944 B）。
- 自托管 runner 侧行为（docker pull、artifact upload、缓存路径约定）未复现。
- `release` job 不依赖 `compile-check`，示例检查失败不会阻止 draft release，待维护者确认是否有意。
- 未合并、未 push、未关闭任何条目。
