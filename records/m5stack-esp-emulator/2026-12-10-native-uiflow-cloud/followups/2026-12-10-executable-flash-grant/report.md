# 报告：默认云授权绑定可执行 Flash

## 目标与上下文

复审要求默认 UIFlow2 会话的云出站权限只在安装程序与已登记官方镜像一致时存在，并且
权限绑定 Flash 中的程序区域（启动区、分区表、OTA 选择数据、全部应用槽）。任何写入
这些区域的行为必须立即撤权并关闭已建立的云连接；每次复位重新测量；只写文件系统的
行为保留权限。

上下文：平台 `m5stack-esp-emulator` base `a78b4ed1f1bf7d33456c01c33f665a47d4f3cb5a`，
运行时 `m5agent/esp32sim` base `8c0f0431ec81017cfc0cfaf62835856c13fbe2e9`。接续
前一位实现者的 6+6 提交（平台 `f869f3db`、运行时 `d740b492`）。运行时只使用
esp32sim，QEMU/esp-emu 不在范围内。

## 结论

- 运行时新增 `--net-flash-region OFFSET,SIZE,SHA256`：启动时测量各区域；SPI 控制器
  的编程/擦除若与区域相交即撤权，复位每次重测，撤权对同一租约不可恢复；区域外写入
  （文件系统、NVS、射频校准）不撤权。
- 服务把这些区域（启动区+分区表、ota 选择数据、类型 0/2/3 应用区，含空闲槽）算进
  会话，并在启动前再次比对；状态经会话快照、`/sessions/{id}/network` 与证据 ZIP
  的 `cloud_egress` 字段暴露：`granted`、`revoked: executable_flash_modified`、
  `denied: unrecognized_image`、`disabled`、`disabled: operator_disabled`。
- 撤权时运行时输出 `cloud egress revoked: executable_flash_modified (active TCP
  flows reset: N)`，已放行的 TCP 流收到 RST，宿主侧套接字立即关闭，后续 DNS 只回答
  模拟本地地址。

## 根因与本轮修复

前一状态的核心逻辑已就位，缺口为：

1. 运行时 release 回归在 `esp32s3` 的 `note_written` 上越界 panic：SPI 命令上报的
   跨度可以超出芯片阵列。已在 `esp32s3/src/bus.rs` clamp 到阵列长度。
2. 生命周期脚本假定了不存在的 `M5_LIFECYCLE_TEST_REGISTRY`。改为服务端运维开关
   `M5_ESP32SIM_UIFLOW_CLOUD_POLICY`（镜像登记表路径，信任级别与仓库内文件相同，
   与既有 DNS 解析器开关同类），并补平台单元测试。
3. `network: null` 会话的创建响应报告 `disabled`，但会话快照、`/network` 证据与
   manifest 省略该字段。已在 `Esp32SimSession` 统一补齐并补测试。
4. 运行时 CLI 与 Device Service 控制协议文档未记录新选项与 `cloud-egress` 通知，
   已补 `docs/cli.md`、`docs/control-protocol.md`。
5. 生命周期脚本复位后立即粘贴程序，来宾还在 ROM/MicroPython 启动阶段，握手套接
   失败。改为等待来宾 REPL 横幅并重试粘贴。

## 环境与命令

- 运行时构建与测试（仓库工作树 `~/.cache/m5agent/wt/esp32sim-uiflow-cloud-egress`）：
  `cargo test --locked --release --workspace -- --include-ignored --skip external_`
  （`ESP32SIM_ROM_DIR` 指向 rollout ROM 目录的副本，另含 S31 ROM 以运行其 ignored
  hello 用例）；
  `cargo clippy --locked --workspace --all-targets -- -D warnings`；
  `cargo clippy --locked --release --target wasm32-unknown-unknown -p esp32sim-wasm
  --features jit-tests -- -D warnings`。全部 `CARGO_BUILD_JOBS=4`、`nice -n 10`，
  由 `lockf ~/.cache/m5agent/heavy.lock` 串行。
- 平台：`python3 -m unittest discover -s platform/tests -p 'test_*.py'`（Python
  3.12.14 venv，Node 22，`--experimental-default-type=module` 需要 ≤22）；
  `runtime_coverage.py --check`、`peripheral_catalog.py --check`、
  `qemu_profiles.py --check`、`project_snapshot.py --check`；
  `npm run --prefix platform/tests test:contracts`；`check_pr_scope.py --base
  origin/main --head HEAD`。
- 设备验证：`scripts/bootstrap-esp32sim-runtime.py --source <fork> --rom-dir <roms>
  --with-c6 --output-dir .work/egress-flash-review/runtime` 得到运行时 receipt；
  由 `.work/egress-flash-review/verify_lifecycle.py` 在 19243 端口启动隔离服务并
  逐用例创建 `uiflow-live` 会话。

## 执行过程与证据

运行时 `6938ce62`，二进制 SHA-256
`7be39b220e1ec64ddeb5a1f591b58db0e769320f64fd4e45cd716b1ee43f3d99`，ROM 取
rollout 目录。六个会话（CoreS3/NanoC6 各两个，加篡改镜像与离线会话）串口标记与
哈希见 `evidence/virtual-device-summary.json`。

CoreS3 撤权会话：`FLASH_GATE_MQTT 20020005` → `FLASH_GATE_PROTECTED_WRITTEN` →
`FLASH_GATE_FLOW_ERROR [Errno 104] ECONNRESET` → `FLASH_GATE_LOCAL_DNS True` →
复位 → `FLASH_GATE_REBOOT_BLOCKED [Errno 104] ECONNRESET`。运行时 stderr：
`cloud egress revoked: executable_flash_modified (active TCP flows reset: 1)`。

CoreS3 只写 VFS：`FLASH_GATE_VFS flash-gate-vfs` → 复位 →
`FLASH_GATE_VFS_REBOOT flash-gate-vfs` 与 `FLASH_GATE_MQTT_REBOOT 20020005`。

“写空闲应用槽”的两个会话使用测试镜像：官方启动区与 factory 应用字节保留，仅在分区表
末尾追加一个空 OTA 应用槽；其摘要只登记在本次运行的策略副本中，未进入仓库登记表。

## 未覆盖项与限制

- NanoC6 复位后来宾未重新关联虚拟 AP：撤权与未撤权会话同样出现，因此与本分支的撤权
  路径无关，属 C6 复位后的关联模型边界；其复位后的来宾侧探针 `NOT VERIFIED`，复位后
  的授权状态（`revoked`）已验证。
- 首次生命周期运行（15:54）在复位后的编程握手上失败，四个设备会话的云状态转移已经
  符合预期；该轮失败记录保留在原始证据中，本轮重测如上。
- 性能基准（`benchmark.py` 对比基线/候选裸运行时）未完成：基线二进制在本机以非零
  状态退出，脚本中止；不作为本轮门禁。
- 浏览器-WASM 来宾执行、完整 MQTT 认证与配对、交互 WebREPL、其他板型、真机、常驻
  部署为 `NOT RUN`。

## 回滚

平台侧回退 `scripts/esp32sim-runtime.lock.json` 到上一运行时并把本分支提交还原即可；
运行时侧单独回退 `6938ce62`，`--net allowlist` 在缺少 `--net-flash-region` 时按 CLI
校验直接拒绝，不会静默降级为不受限的 SOCK 出口。
