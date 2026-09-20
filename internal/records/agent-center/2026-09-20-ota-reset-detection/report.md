# OTA 中途重启的即时判定与复原因可见化 报告

## 背景

- 网页端对 5 台 P4 做 OTA：matrix（canary，单独执行）成功升级到 0.2.1；
  随后 4 台并发、以及拆成单台的多次重试，都表现为"rollout 节点一直 dispatched、命令一直 acked"。
- 用户要求先落地平台侧改动：让中台能立刻判定并说清"节点在 OTA 中途重启"，同时让固件把复原因带上来。

## 结论

1. **观测事实**：失败节点都经历了 `command.ack` → `command.progress`（ota_download 0%~60%）
   → 静默 → 约 6~7 秒后 `node.registered`（fw 仍是旧版本、boot_id 变新）。
   即 OTA 下载途中设备复位，命令没有终态。
2. **平台缺陷**：命令"先 ack、完成才发结果"，复位即无结果；而 `upsert_node_registration()` 里的
   重启恢复逻辑显式排除 `self_update`（`op!='self_update'`），因此命令永远停在 `acked`，
   rollout 只能在 15 分钟 node_timeout 后报一个不指向真因的 `ota_node_timeout`。
3. **修复**：新增 `store.mark_ota_nodes_reset()`，在节点注册/心跳时用"boot_id 变化 + 版本不是目标版本"
   作为证据立刻判失败，并区分两种形态（下载中断 / 写入完成却回滚）；固件侧补充 reset_reason 上报，
   并把进度上报移出下载循环（原实现每个 10% 进度会同步 POST，超时 10 秒，会拖住下载本身）。

## 改动范围

| 位置 | 改动 |
| --- | --- |
| `center_server/center_server/store.py` | 新增 `mark_ota_nodes_reset()`；`confirm_ota_node()` 允许 `ota_node_reset`/`ota_node_rollback` 的迟到确认恢复 |
| `center_server/center_server/main.py` | 注册与心跳路径调用新判定，产生 `ota.node_reset` / `command.failed` 事件；`node.registered` 带 `reset_reason` |
| `center_server/center_server/schemas.py` | 接收 `reset_reason` / `reset_reason_name` |
| `center_server/tests/test_control_plane.py` | 3 个回归用例 |
| `center_server/center_server/__init__.py` | 服务版本 0.1.1 → 0.1.2 |
| `main/app_center.c` | 注册报文新增 `reset_reason` / `reset_reason_name`（`esp_reset_reason()`） |
| `main/app_cmd.c` | 进度上报改为独立任务 + 队列（非阻塞，深度 4，满则丢最旧） |
| `CMakeLists.txt` / `docs/P4_OTA_WIRED_MIGRATION.md` | `PROJECT_VER` 0.2.1 → 0.2.2 |

兼容性：不改变既有状态名与 API；新增错误码 `ota_node_reset` / `ota_node_rollback` /
`node_reset_during_ota`；对同一 boot_id 的重连行为保持不变。

## 执行与验证

```text
py_compile（center_server 5 个文件）          -> OK
unittest（74 个用例，含 3 个新增）            -> OK
node --check web/app.js web/ota.js           -> OK
manage.sh build v5.5.4 / esp32p4             -> succeeded，bin SHA-256 7acddd13…，app version 0.2.2
launchctl kickstart …esp-flasher-center      -> /health version=0.1.2，5 台节点 online
git push origin main (f210ef9..7a98b8d)      -> 直推，无 PR
```

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | PASS | 固件容器构建成功，产物版本 0.2.2 |
| flash | NOT RUN | 未烧录 0.2.2 |
| transport | PASS（历史） | 失败节点确实下载到 10%~60% 才静默（证据时间线） |
| device_response | NOT RUN | 未做设备侧复现 |
| data_behavior | PASS | 单元测试覆盖：立刻判失败、同 boot_id 不误判、回滚单独区分 |
| visual_or_physical | NOT RUN | 不涉及 |
| delivery | PASS | 代码直推内部 GitLab `main`（`be7a600`、`7a98b8d`） |
| deployment | PASS | 中台已重启并运行 0.1.2，节点全部重新注册 |

## 验证边界

- 实机上"复位 → 立刻判失败"未复现（那批 rollout 在中台重启前被人工取消），目前只有单元测试证据。
- 0.2.2 固件未烧录：reset_reason 上报与非阻塞进度尚无设备侧证据。
- **三个节点在 OTA 中途复位的根本原因仍未定位**。中台现在能给出"是复位、以及复位原因"，
  但要做因果修复还需要：0.2.2 的 reset_reason（brownout/panic/wdt），或复现时接 P4 控制台日志。

## 风险与回滚

- 不可逆操作：无（未烧录、未擦除、未改设备配置）。
- 判定为 `ota_node_reset` 的节点仍可被 rollout `resume` 重试（resume 会把 failed 节点重置为 pending）。
- 回滚：反向应用 `patches/0001`（中台）或 `patches/0002`（固件）后重启中台即可；
  固件不烧录则 0.2.2 不生效。
