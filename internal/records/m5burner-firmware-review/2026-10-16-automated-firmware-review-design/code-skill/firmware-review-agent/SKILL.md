---
name: firmware-review-agent
description: "M5Burner 固件/资料修订的自动化审查：从 agent-review 待审队列发现条目，做内容合规与静态固件检查，通过受控 Broker 在设备测试中心实机烧录并采集串口/屏幕/功能证据，组装结构化证据后提交 passed/conclusion。Use when Codex needs to review pending M5Burner firmware versions or project/version material revisions, verify a待审 BIN matches its declared SHA-256, or run a real-hardware acceptance test before approving a firmware submission."
---

# Firmware Review Agent

M5Burner 的固件上架审查。**内容合规 + 实机验证**双重门槛：内容违规或未完成实机运行的条目
一律不得 `passed=true`。

> 设计文档与缺口分析见 `docs/DESIGN.md`（本仓库同级目录）。本文件只描述可执行契约。

## 硬性规则（违反即停止）

1. **绝不直连 Burner 或测试中心。** 只调用 Review Broker 的窄接口；token 只存在于 Broker 的
   安全配置中，不进入本 Skill、提示词、日志、证据或回复。
2. **绝不跳过 SHA-256 校验。** 必须用服务端 `binFile.sha256` / `binFile.fileSize` 校验**实际
   下载到的 BIN**；不一致 → 隔离，禁止烧录，禁止 `passed=true`。
3. **绝不把 `task.state=passed` 当成应用 PASS。** 应用结论必须由串口断言、屏幕/图像、
   REPL/协议输出或测量证据单独支撑，否则最高 `PARTIAL`。
4. **写设备动作必须走审批。** flash / reset / power / repl / camera-capture 绑定参数哈希，
   参数变化即需重新审批。没有审批就不烧录。
5. **提交是最后一步且不可安全重试。** 只有证据齐全后才提交；提交超时先重查 pending，
   结果不明时转 `SUBMIT_UNKNOWN` 并交人工，绝不自动重复提交。
6. **不调 admin / OTA / 低层命令 / 节点注册心跳 / 事件写入 / 生产配置。**

## 前置配置（由 Broker 提供，不在 Skill 内）

| 变量 | 含义 |
| --- | --- |
| `REVIEW_BROKER_URL` | 本地 Broker 基址 |
| `REVIEW_KIND` | `firmware_version` 或 `project_revision` |
| `REVIEW_POLICY` | 策略文件：实机门槛、设备白名单、内容规则版本 |

Burner Agent token 与测试中心地址**由 Broker 持有**，所有请求经 Broker 转发。

## 流程

1. `review.list_pending(kind)` → 取待审条目（分页）。
2. `review.claim(kind, object_id)` → 本地单写者登记（TTL 租约）。
3. **L0 内容审查**：解析 `firmwareDescription` / `versionDescription`（Markdown JSON
   `{"format":"markdown","content":"…"}`），判定暴力/色情/违法等违规与字段完整性。
   命中违规 → `passed=false`（**不烧录**）。
4. **L1/L2 静态检查**：`review.verify_bin(object_id)` 下载并复算 sha256/size；解析 ESP 镜像
   魔数、分区表、版本号、关键字符串；与 `deviceNames`/文件名/版本号做一致性比对。
5. **选机**：`lab.list_devices()` → 用 `deviceNames` 匹配 `target.profile_name` /
   `display_name` / `notes`；排除 offline / busy / reserved / maintenance / 备注标记借出的节点。
   无匹配 → 按策略（默认 fail-closed）→ `passed=false`。
6. **审批**：`lab.request_approval(action_type, parameters)` → 等待 `approved`（参数哈希一致）。
7. **租约**：`lab.acquire_lease(profile, ttl_ms)` → 保存 `lease_id` / `X-Device-Lease`。
8. **上传 artifact**：`lab.upload_artifact(...)`（Broker 强制校验 sha256）。
9. **烧录 + 启动 + 断言**：`lab.run_task({task_type:"flash_and_smoke_test", checks:[serial_expect(+camera_evidence)]})`。
10. **采集证据**：task 终态、commands、events、`boot10`/`tail10`/`full` 串口、
    `serial-camera-evidence` 帧、`fixture-measurements`。
11. **功能判定**：按检查项逐条给 `PASS/PARTIAL/FAIL/NOT RUN`。
12. **组装证据**（见 `references/evidence-schema.json`）→ 生成 `conclusion`（≤200 字符）。
13. **提交**：先重查 pending 确认条目仍在且内容未变 → `review.submit(kind, id, passed, conclusion)`
    → 记录 `beforeStatus/afterStatus`。
14. **释放**：`lab.release_lease(id)`；归档证据；更新工作记录。

## 状态机

```
DISCOVERED → CLAIMED → CONTENT_REVIEW → STATIC_CHECKS → DEVICE_SELECT
→ APPROVAL_PENDING → LEASED → DOWNLOADED → HASH_VERIFIED → ARTIFACT_UPLOADED
→ FLASHING → BOOTING → SERIAL_ASSERT → SCREEN_EVIDENCE → FUNCTION_TEST
→ EVIDENCE_READY → SUBMITTING → DONE

REJECTED_CONTENT | BLOCKED_NO_DEVICE | QUARANTINED_HASH | FAILED_HARDWARE | SUBMIT_UNKNOWN
```

## 错误分类

| 错误码 | 可重试 | 影响结论 |
| --- | --- | --- |
| `E_DISCOVERY` | 是（退避 ≤3） | 不产生结论 |
| `E_DOWNLOAD` | 是（≤3） | 不产生结论 |
| `E_HASH_MISMATCH` | 否 | `passed=false` + 隔离 |
| `E_NO_DEVICE` | 有限 | 按策略 `passed=false` |
| `E_DEVICE_UNAVAILABLE` | 是（换机） | 无可用则失败 |
| `E_APPROVAL` | 否（需人工） | 阻塞，不烧录 |
| `E_FLASH` | 是（降档 ≤115200） | 失败 → `passed=false` |
| `E_SERIAL_EMPTY` | 是（先查供电/uart_trusted） | 无证据 → `passed=false` |
| `E_ASSERT_TIMEOUT` | 否 | 失败 |
| `E_EVIDENCE_MISSING` | 是（≤2） | 该检查项 `NOT RUN` |
| `E_POLICY_CONTENT` | 否 | `passed=false` |
| `E_SUBMIT` | 有限（5xx 1 次） | 转 `SUBMIT_UNKNOWN` |
| `E_SUBMIT_UNKNOWN` | 否（人工） | 不重复提交 |
| `E_INTERNAL` | 是 | 交由恢复流程 |

## 证据目录

见 `docs/DESIGN.md` §5。核心：`manifest.json` / `result.json` / `content-review.json` /
`static/` / `hardware/` / `submission/` / `agent/`。

## 日志规范

- 结构化 JSONL，每行一个事件，含 `ts` / `run_id` / `state` / `code` / `detail`。
- 脱敏：token、内网 URL/IP、节点 ID、MAC、序列号不落日志；节点用 hash 短标识。
- 时间统一 UTC ISO-8601，同时记录 `device_ts_ms` 便于与串口/相机对齐。

## 验收

见 `docs/DESIGN.md` §8（A1–A10）。**写设备项在未获显式授权前一律 `NOT RUN`。**

## 只读 smoke test

```bash
python3 scripts/review_probe.py --pending-only
python3 scripts/review_probe.py --verify-bin --limit 1
python3 scripts/review_probe.py --match-devices
```
