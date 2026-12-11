# PR #462 独立评审报告（SVC-04 退役路由收口）

## 1. 任务与结论

评审对象：`https://github.com/m5agent/m5stack-esp-emulator/pull/462`
head `e22377894389af0bcbc07857674e75bedd6e7931`，base `f8419d1c`（merge-base 等于
origin/main，无需 rebase）。验收目标：新 Device Service 会话与 Preview 只走 esp32sim；
其余默认回退必须改路由或在分配租约前返回带字段名的 409。

结论：**PASS**，已以 merge commit 合并：`f53417c189091cc418234380c78f4c08e02d4b9d`。
未做常驻服务切换与部署。评审没有改动 PR 代码（未发现需要 hotfix 的缺陷）。

## 2. 完整性审计：还有没有选择 qemu/esp-emu 的路径

新增的单一入口是 `platform/tools/device_service_runtime.py:21` 的 `session_runtime()`：
`qemu*`、`esp-emu`、`network` → `409 retired_runtime`（`field=runtime`），其他非
`esp32sim` 值 → `400 unsupported_runtime`。调用点只有两处，且都在分配之前：

| 入口 | 位置 | 说明 |
| --- | --- | --- |
| `POST /sessions` | `platform/tools/device_service.py:14590` | 在 `device_id` 校验、字段校验、idempotency 和 `self._lock` 之前 |
| `POST /previews` | `platform/tools/preview_service.py:148` | 在 `store.create` 与 `_allocation_guard` 之前 |
| radio pair | `platform/tools/device_service.py:14433` | 内部固定 `runtime=esp32sim` |

设备目录（`_public_device`，`platform/tools/device_service.py:13716`）只输出
`runtime: esp32sim` 与 `runtimes.esp32sim`；`M5_SERVICE_LEGACY_REVIEW_CATALOG` 已删除
（`device_service.py` 不再读取），`docs/device-service-api.md:44` 明确其无效。
`_review_sta_capability`（`device_service.py:13861`）固定 `backend_ready=False`，
因此 `review_sta.runtime` 恒为 `esp32sim`。

剩余 qemu/esp-emu 引用与状态（均为不可达或显式历史工具）：

| 位置 | 内容 | 状态 |
| --- | --- | --- |
| `device_service.py:15036`、`:15292`、`:2946`、`:1352`、`:1621` | qemu-ble/qemu-unified/`network`/QEMU 烧录分支 | 新会话不可达（`session_runtime` 先行 409）；保留用于历史会话恢复 |
| `device_service.py:13474` 等 restore 路径 | 按历史记录里的 runtime 恢复 | 正确：历史回执保留原运行时 |
| `review_sta_config.py:332` | `"esp32sim" if native else "qemu-wifi"` 分支 | 调用方固定 `backend_ready=False`，qemu-wifi 分支不可达 |
| `device_service.py:13007-13023`（`M5_TAB5_DSI_*`、`M5_TAB5_USERDEMO_CODEC_PART`） | 仅旧 Tab5/esp-emu 会话类使用 | 新会话固定 `Esp32SimDeviceSession`，不可达；但 `docs/device-service-api.md:3820-3837` 仍以现在时描述，建议后续标注为历史（非阻塞） |
| `user_firmware_matrix.py:102`、`:1678` | 期望文件可写 qemu*，PM1 updater 仍判 `runtime=="qemu"` | 内部回归工具，默认值已改 esp32sim；历史样例若显式写 qemu 会 409（显式、可诊断） |
| `worker_agent.py:1235` | 默认能力标签 `"qemu": True` | 只是 worker 能力广告，不选择后端；建议随文档清理（非阻塞） |
| `device-service.openapi.yaml:6192-6200` | `NetworkExecution` 描述仍写 `runtime=qemu-wifi` 接受 `generic-observe` | 仅为 schema 描述，创建时 `runtime` 已是 `const: esp32sim`；文档瑕疵（非阻塞） |
| `platform/web/*.js` | `sessions.js:940`、`device.js:53`、`device-shell.js:216` | 只用于展示历史 QEMU 会话/目录状态；创建请求不带 `runtime` |

结论：没有任何“省略 runtime 就落到 qemu”的默认路由残留。

## 3. 409 语义与副作用

`platform/tools/device_service.py:14618-14657` 在以下顺序返回带 `field` 的 409：
`device_identity`/`wifi_monitor_fixture`、`runtime_env`、`network.profile`（含
`nanoc6-hci-ble` 的替代提示 `ble`）、`network.*` 流夹具、`nvs`、
`storage.filesystem`、Tab5 `audio_capture`/`uiflow_startup`。之后才做
backend readiness、idempotency（`:14812`）与资源分配。

实测（隔离实例，会话历史保留）：

```
runtime=qemu         409 retired_runtime        field=runtime
runtime=network      409 retired_runtime        field=runtime
nanoc6-hci-ble       409 not_supported_on_runtime field=network.profile
nvs                  409 nvs_not_supported       field=nvs
leases before/after  0 / 0     sessions_created_by_rejections 0
```

`POST /previews` 同样对退役运行时返回 `409 retired_runtime`；Preview 不接受
`nvs`/`device_identity`/非空 `network`，返回 `400 invalid_preview_request`（先于任何分配）。

## 4. 行为变化是否记录

`docs/device-service-api.md` 新增 `Native esp32sim sessions` 与准入表，逐字段给出
409/替代项（`ble` 替代 `nanoc6-hci-ble`、`sticks3-open-softap-provisioning`、
`review-sta`、`monitor-probe` QOM 输入、StopWatch 固定 NVS 例外等）；
`docs/esp32sim-migration.md` 删除旧默认并说明 409；`docs/project-status.md`、
`docs/validation-ledger.md`、`docs/project-snapshot.md` 同步。OpenAPI 把创建时
`runtime` 收敛为 `const: esp32sim` 并声明 `retired_runtime`。

## 5. 常驻 reviewer 客户端检查（只读代码）

对 `~/Library/Application Support/m5agent/firmware-review-service`（8790，指向 18853）：

- **普通整机任务安全**：`app.py:2817 preferred_device_runtime()` 只有 esp32sim
  ready 时返回 `esp32sim`，否则 `RuntimeAdmissionError("... qemu is retired")`；
  `app.py:5778-5784` 对普通任务发送 `runtime=esp32sim, network=null,
  ready_marker=""`。本评审用同一 body 实测：`202` → `running` → `stopped`。
  同会话 `review-sta` 路径 `review_sta_network.preferred_runtime()` 也返回
  esp32sim（目录现只广告 esp32sim）。
- **显式旧夹具通道仍带退役名**（切换 reviewer 前必须 companion 改动，均会 fail-closed）：
  `app.py:5796`（Unit 夹具硬写 `runtime="qemu"`；且 `app.py:5489` 要求 qemu 才会
  进入，esp32sim 板现在会在计划阶段转 manual_review）、`app.py:3106`（diagnostic →
  `network`）、`app.py:3133`（softap → `qemu`）、`app.py:3165`（unified →
  `qemu-unified`）、`app.py:5519`（managed Core2 → `qemu`）、`audio_review.py:263`
  （audio → `qemu`）。
- **能力广告不匹配**：`sticks3_provisioning_review.py:24-28`、
  `native_softap_review.py:57`、`sta_time_review.py:20-28` 期待
  `native_network.*_fixture.runtime == "qemu-wifi"`；新目录广告 `esp32sim`，
  这些通道会先以 `E_*_UNAVAILABLE` 拒绝，不会发出退役请求。属于 reviewer
  侧待更新项，不影响本 PR 的 default-routing 目标。

## 6. 独立复跑（virtual-device validation）

隔离实例：端口 19173，独立 state 与 token；runtime = `native-esp32sim`
（commit `505246cf`，binary `b1ca9eef…`，ROM `c0ce0f33…`/`788e1d38…`）。
所有请求省略 `runtime`。

| 用例 | 请求 | 结果 |
| --- | --- | --- |
| CoreS3 官方 UIFlow2 v2.5.5 云启动 | `uiflow_startup.mode=cloud` + 目录广告的 `60441fe0…` | `202` → `cloud_egress=granted`（DoH 解析成功），firmware `9867ac7f…`；原版启动画面显示六位 Access Code，两次独立会话 MAC/码都不同；证据 ZIP 与停机均成功 |
| 评审默认 shape | `runtime=esp32sim, network=null, ready_marker=""` | `202` → `running` → `stopped` |
| StickS3 原版配网 | `network.profile=sticks3-open-softap-provisioning`，固件 `9627c7bc…`（由开源 release + Arduino 2.0.17 bootloader/分区复建，8 MiB 哈希一致） | 10 项 check 全 PASS（门户 DHCP/ARP/HTTP、表单保存、STA DHCP/ARP、DORA=2、双向 TCP=2）；pcap `PASS`；停机后 `cleanup_completed=true` |
| NanoC6 原生 BLE | 复建 `bleprph_wifi_coex`（IDF 5.5.5 `b774170f`）`ble.active_scan=true` + restricted STA | 16/16 PASS：WPA2/DHCP/ICMP、广播、连接、ATT `00`、断开、BLE 与 ICMP 交织；ATT 错误为空 |
| 三条 409 | 见第 3 节 | 409 + 字段名，租约前后 0 |

## 7. 测试与检查

```
PYTHONPATH=platform/tools python3 -m unittest discover -s platform/tests -p 'test_*.py'
  Ran 2692 tests in 205.367s — OK (skipped=10)     [Node 22.23.5]
  10 skips = 2× littlefs 运行库缺失、1× 可选 pinned 编译器、7× pinned UIFlow 源码未检出
  首次用系统 Node 26 运行出现 4 个失败，均为 `node: bad option:
  --experimental-default-type=module`（环境不兼容），Node 22 下全部通过

runtime_coverage.py --check            RUNTIME_COVERAGE_OK
peripheral_catalog.py --check          PERIPHERAL_CATALOG_OK
qemu_profiles.py --check               QEMU_PROFILES_OK
project_snapshot.py --check            PROJECT_SNAPSHOT_OK
npm run --prefix platform/tests test:contracts   exit 0
python3 -m compileall -q platform tests          exit 0
git diff --check origin/main...HEAD              clean
check_pr_scope.py --base origin/main --head HEAD PASS (new_blobs 51, errors [])
gh pr checks 462   platform-contracts pass / network-namespace-policy pass（两次 run 均通过）
```

证据摘要中的 `source_services` 四份哈希与 head 实际文件一致；`docs/evidence/
2026-12-11-svc-04-routing/summary.json` 与实现者记录相符。实现者证据里的
`binary_sha256=95c610cf…` 是 505246cf 的本地构建；发布 rollout 的同一 commit 二进制是
`b1ca9eef…`，本复跑用后者，功能结果一致但二进制身份不同（证据绑定差异，非缺陷）。

## 8. 未覆盖与剩余项

- `NOT RUN`：物理硬件、浏览器 WASM、常驻 reviewer/设备服务切换、账号绑定、
  AIFlow HTTP 审计 131 例（实现者已跑，本评审只做 3 条 409 负控）。
- StickS3/StopWatch 之外的历史 `qemu-wifi` 夹具（open-softap、sta-time）随 reviewer
  更新前不可用，已在第 5 节记录。
- 建议后续（非阻塞）：清理 `M5_TAB5_DSI_*` 与 OpenAPI `NetworkExecution` 的过时现在时描述；
  给 reviewer 增加 companion patch profile，替换 Unit/audio/diagnostic/softap/unified 的
  退役运行时常量与 `*_fixture.runtime == "qemu-wifi"` 判定。

## 9. 清理与路径

- 已删除评审 worktree `~/.cache/m5agent/wt/svc-04-review` 与实现者 worktree
  `~/.cache/m5agent/wt/svc-04`，删除已合并本地分支 `t3/svc-04`、`t3/svc-04-review`，
  远端分支由 GitHub 删除。
- 端口 19173 已释放；复核无本任务残留进程；未触碰 8787/8790/8830/18853/18963/18970-18972。
- 原始证据（含会话 MAC/Access Code 的帧与 pcap）仅在本地归档
  `~/Documents/agent-work-logs-local-archive/2026-12-11-svc-04-independent-review/`。
