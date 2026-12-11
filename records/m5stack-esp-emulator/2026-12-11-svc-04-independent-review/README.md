# SVC-04 独立评审与合并：新会话只准入 esp32sim

- 日期：2026-12-11
- 层级：`review` + `virtual-device validation` + `delivery`
- 结论：**PASS**。平台 PR [#462](https://github.com/m5agent/m5stack-esp-emulator/pull/462) 无
  default-routing 回退残留，409 全部在租约前给出且带字段名；独立复跑 CoreS3 云启动、
  StickS3 配网、NanoC6 BLE 全部通过，合并提交
  `f53417c189091cc418234380c78f4c08e02d4b9d`。
- 关键边界：常驻 reviewer（8790）与常驻设备服务（18853）未切换；reviewer 的显式旧夹具通道
  （unit/audio/diagnostic/softap/provisioning/sta-time/unified）仍硬编码退役运行时常量，
  切换前需要 companion 改动，详见 `report.md` 第 3 节。

## 关键证据

| 项目 | 结果 |
| --- | --- |
| 平台 PR | #462 head `e2237789`，CI `platform-contracts`/`network-namespace-policy` 通过 |
| 合并 | merge commit `f53417c189091cc418234380c78f4c08e02d4b9d`，base `f8419d1c`（无需 rebase） |
| 平台测试 | 2,692 tests，`OK (skipped=10)`，Node 22.23.5（Node 26 会因 `--experimental-default-type` 报 4 个环境失败，已排除） |
| CoreS3 `uiflow_startup` | `cloud_egress=granted`，原版 v2.5.5 启动画面显示六位 Access Code；两次独立会话的 MAC 与码不同 |
| StickS3 配网 | `sticks3-open-softap-provisioning` 全 10 项 check PASS，2 个 DORA、2 条双向 TCP、停机后 `cleanup_completed=true` |
| NanoC6 BLE | `ble.active_scan` 16/16 PASS（ATT `00` 读、连接/断开、ICMP 交织），固件为按 README 复建 |
| 409 负控 | `retired_runtime`/`network.profile`/`nvs` 三条均 409 且租约前后为 0 |

## 证据导航

- 完整报告：[report.md](report.md)
- 机器可读：[run.json](run.json)
- 原始帧、pcap、ZIP、会话 JSON：仅存于本地
  `~/Documents/agent-work-logs-local-archive/2026-12-11-svc-04-independent-review/`
  （含会话 MAC/Access Code，未公开发布）。

## 未覆盖

物理硬件、浏览器 WASM、常驻服务切换、reviewer 部署与账号绑定均为 `NOT RUN`。
