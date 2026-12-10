# 完整报告：第三次独立复核 UIFlow2 云端出站与执行区撤权

## 1. 背景与目标

esp32sim #55 / 平台 #449 给默认原生 UIFlow2 会话增加“固定 IPv4 地址与端口”的
云端出站授权，并把授权绑定到会话实际安装的可执行 Flash。前一位独立复核在
经典 ESP32 与 C3 上发现：映射加载器（`load_bytes` 经缓存 MMU 写入 Flash）能改
写数组而不会通知执行区监视，S3 与 C6 没有这个问题。本次任务是从其状态继续，
选择“小范围修复”而不是把板型移出默认授权集合。

另需补齐：S3/C6 的写入路由完整性、DNS 固定与 CNAME 链、端口隔离与流上限、
NanoC6 复位后关联异常是否既有、最终头重跑、门禁与合并。

## 2. 根因与假设

- **假设**：`esp32::SocBus::memory()` 与 `esp32c3::SocBus::resolve()` 会把缓存 MMU
  窗口落到 `flash` 缓冲区；`load_bytes` 直接写该缓冲区，未调用
  `flash_written`/`flash_written` 通知，因此监视器看不到这次写入。S3 的
  `load_bytes` 已按 `SRC_FLASH` 通知，C6/P4 的加载器不会写可执行区。
- **验证**：新增两片单元回归，用 `Measurement::parse` 绑定一个 Flash 字节，
  通过 `load_bytes` 经 MMU 映射窗口写同一字节；授权撤销、复位复测保持、写回
  相同字节不重开租约三项都通过。修复前该断言失败（加载器写后授权仍为
  `Some(true)`）。
- **平台侧**：默认授权集合由 `Board::supports_default_station()` 决定，经典
  ESP32（chip 0）在内，C3 只影响 CLI；因此本次修复同时覆盖平台默认会话与
  CLI 的 `--net-flash-region`。

## 3. 改动

fork（#55，合并提交 `c0c305c5`，复核头 `d7386ba8`）：

- `esp32/src/bus.rs`：`load_bytes` 在写入落在 Flash 时通知
  `StationLink::flash_written`；新增 `mapped_flash_loader_revokes_a_cloud_grant`。
- `esp32c3/src/bus.rs`：同上；新增同名回归。
- 文档：PR 描述补充两片的加载器路由与回归说明。

平台（#449，合并提交 `241cb863`，复核头 `d17c124e`）：

- `scripts/esp32sim-runtime.lock.json` 重钉到 `c0c305c5`。
- `docs/device-service-api.md`：明确每片绑定监视的板型都上报 SPI 控制器、
  加载器与映射窗口写入。
- 新增 `docs/evidence/2026-12-10-native-uiflow-cloud/final-review-summary.json`
  并在证据 README 增加“第三次复核”一节（逐会话镜像、串口、ZIP 哈希）。
- `docs/validation-ledger.md` 追加本次结果；`docs/project-backlog.md` 新增
  `RUNTIME-12`（C6 复位后 STA 重关联）；`docs/runtime-model-gap-register.md`
  增加同名缺口与关闭条件；`docs/workstreams.md`、`docs/engineering-handoff.md`
  同步任务清单；`docs/project-snapshot.md` 重新生成。

兼容性：默认授权集合、策略 schema、API 字段与错误码不变；仅新增一条对映射
窗口写入的通知与回归。已知行为变化是：此前能在默认会话里绕过撤权的
“映射窗口写 Flash”现在会立即撤权（这正是修复目标）。

## 4. 环境与命令

- fork 门禁（review 工作树，`CARGO_BUILD_JOBS=4`，共享 heavy.lock）：
  - `cargo build --locked --release --workspace`
  - `cargo clippy --locked --workspace --all-targets -- -D warnings`
  - `cargo clippy --locked --release --target wasm32-unknown-unknown -p esp32sim-wasm --features jit-tests -- -D warnings`
  - `ESP32SIM_ROM_DIR=<rollout roms> S31_ROM_ELF=<S31 rom> cargo test --locked --release --workspace -- --include-ignored --skip external_`
- 平台门禁（Python 3.12 + littlefs/Pillow venv，Node 20.20.2）：
  - `python3 -m unittest discover -s platform/tests -p 'test_*.py'`
  - `npm run --prefix platform/tests test:contracts`
  - `runtime_coverage.py --check`、`peripheral_catalog.py --check`、
    `qemu_profiles.py --check`、`project_snapshot.py --check`
  - `git diff --check`、`platform/tools/check_pr_scope.py --base origin/main --head HEAD`
- 设备复测：自有端口 19178/19179/19181/19182，独立状态目录；运行时用
  `esp32sim-runtime.lock.json` 同款方式从 `c0c305c5` + 服务补丁重建，
  二进制 SHA-256 `03c5752d…`；对照运行时为 `6647ee1b`（撤权前）。

## 5. 复测结果

| 会话 | 设备 | 初始 | 结束 | 结论 |
| --- | --- | --- | --- | --- |
| vfs | CoreS3 | granted | granted（复位后） | PASS |
| vfs | NanoC6 | granted | granted（复位后） | PASS（复位后不关联，既有） |
| official | Core2 | granted | granted | PASS（MQTT `20020005`） |
| offline | CoreS3 | disabled | disabled | PASS |
| altered | CoreS3 | denied: unrecognized_image | denied | PASS |
| arduino | Core2 | denied: unrecognized_image | denied | PASS |
| ota | CoreS3 | granted | revoked（复位后仍 revoked） | PASS |
| ota | NanoC6 | granted | revoked（复位后仍 revoked） | PASS |
| ota（来宾写） | Core2 | granted | granted | FAIL：镜像自身 `abort()`；对照同样复现 |

- 撤权会话：`R3_FLOW_ERROR [Errno 104] ECONNRESET`（已放行流被复位）、
  `R3_REVOKED_TCP [Errno 104] ECONNRESET`（撤权后新连接被拒）；CoreS3 复位后
  `R3_REBOOT_BLOCKED [Errno 104] ECONNRESET`。
- 既有行为 1：NanoC6 复位后 `R3_WIFI_REBOOT False`，在 `6647ee1b` 运行时同样
  复现，登记 `RUNTIME-12`。
- 既有行为 2：Core2 官方镜像的 `esp32.Partition`/`esp.flash_write` 写入在写
  调用内 `abort()`（`reset_count` 2），在 `6647ee1b` 运行时同样复现；Core2
  的默认授权与 broker 连通仍验证，写入撤权由经典 ESP32 单元回归覆盖。

## 6. 门禁与合并

- fork：2,321 passed / 0 failed；clippy native 与 wasm32 通过；PR CI `test` 通过。
  #55 以 merge commit 合并为 `c0c305c5`，标签
  `m5-milestone-uiflow-cloud-egress-20261210` 已推送；合并树与复核头相同，
  重建二进制 SHA-256 相同。
- 平台：2,674 tests OK（11 skipped）、Node 契约、校验器、`git diff --check`、
  `check_pr_scope` 全部通过；CI 三个检查全绿后 #449 合并为 `241cb863`。

## 7. 未覆盖与风险

- MQTT 认证/配对、云端触发的来宾程序、交互式 WebREPL、浏览器-WASM 来宾执行、
  物理硬件与 RF/功耗/光学/机械属性：NOT RUN。
- Core2 来宾级写入撤权、Tab5 侧车动态撤权、非登记板型：NOT RUN / NOT VERIFIED。
- 回滚方式：回退运行时锁到 `6647ee1b` 或撤销 #449；运行时侧回退
  `c0c305c5` 中两处 `load_bytes` 通知即可恢复旧行为（不建议，属安全回归）。
