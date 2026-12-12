# PR #479 第九轮独立复核报告

PR：[#479](https://github.com/m5agent/m5stack-esp-emulator/pull/479)，base `main`。
本轮复核范围是 `f77149053963e5c50408c8d145d756339d41cc5e..9c5009475883b31f936ab52ee633b31231e616c2`，
只改 Device Service 的启动配置校验。第八轮报告记录了两处 `--worker-state` 误配置，本报告
验证修复并检查路径归一化边界。

## 背景与假设

服务在 `<state-dir>/.device-service.lock` 上持有排他锁。worker 注册表用
`os.replace` 原子替换 `--worker-state` 指定的文件；若该路径就是服务锁，替换会把锁留在一个
已 unlink 的 inode 上，第二个进程可以重新加锁。若派生 worker 锁（`<worker>.lock`）与服务锁
同名，单个进程会和自己的锁冲突而启动失败。

本轮假设：启动前把 worker 状态文件与其派生锁解析成规范路径，并拒绝落在服务锁或其他保留
状态路径上的配置，即可挡住这两类误配置而不影响正常配置。

## 改动范围

`platform/tools/device_service.py`：新增 `SERVICE_STATE_LOCK`、`RESERVED_SERVICE_STATE` 和
`_validate_worker_state_path()`；默认 worker 路径上移到 `__init__`，校验在 `mkdir` 和打开
服务锁之前执行。
`platform/tools/worker_registry.py`：抽出 `lock_path_for()`，行为不变。
`platform/tests/test_device_service.py`：新增冲突矩阵测试，并在双进程测试中补两项断言。
`docs/device-service-api.md`、`docs/project-snapshot.md`：说明与生成快照。

## 执行环境

```sh
git worktree add --detach <worktree> f77149053963e5c50408c8d145d756339d41cc5e   # 基线
python3 <tree>/platform/tools/serve.py <port> --bind <loopback> \
  --state-dir <state> --api-token-file <temp-file> [--worker-state <path>]
```

每次运行使用独立状态目录与临时凭据文件，端口为复核者自有端口。两进程测试用第二个服务以同一
`--state-dir` 和另一个 worker 文件启动。

## 修复前后

| 配置 | 基线 `f7714905` | 候选 `9c500947` |
| --- | --- | --- |
| 全新目录 + `--worker-state <state>/.device-service.lock` | 退出 1，`worker state is unreadable` | 退出 1，`worker_state_path_conflict`，未创建状态目录 |
| 旧目录（锁文件已是合法 worker JSON）+ 同配置 | 启动成功；第二个进程用另一 worker 文件也能启动（锁绕过复现） | 启动前拒绝，错误同上（与文件内容无关） |
| 全新目录 + `--worker-state <state>/.device-service` | 退出 1，`another worker process owns this state directory` | 退出 1，`worker_state_path_conflict`（worker lock file） |
| 正常自定义 `--worker-state <tmp>/custom/worker.json` | 启动成功 | 启动成功 |
| 默认 worker 路径 | 启动成功 | 启动成功 |
| 正常服务 + 第二个进程 `--worker-state <state>/second-worker.json` | 拒绝 | 拒绝，`device_service_state_locked`，未创建第二个 worker 文件 |

被拒绝的配置在状态目录不存在时也不会创建该目录，因此不会留下半初始化的状态。

## 路径归一化

用真实启动路径与直接调用校验函数两种方式覆盖了 23 个写法，结果均符合预期：

- 绝对、相对、含 `..` 的服务锁路径：拒绝；
- `.DEVICE-SERVICE.LOCK`、`.Device-Service.Lock`：拒绝（卷为 APFS 大小写不敏感，大写写法确实解析到同一文件）；
- 文件符号链接、目录符号链接、状态目录本身以符号链接给出、两层符号链接：拒绝；
- 指向锁文件的第二个硬链接（作 worker 状态文件或作派生锁）：拒绝；
- worker 状态等于状态目录本身、位于 `sessions/`、`artifacts/` 内、SQLite `-wal`、`workbench-instance-id`：拒绝；
- 不相关的自定义路径、默认 `<state>/worker.json`、同前缀但不同名的 `.device-service.lockx`：接受。

## 常驻服务配置

只读核对两个 launchd plist 及其引用的启动脚本：两者都通过 `run.sh` 启动，都没有传
`--worker-state`，也都未设置 `M5_WORKER_STATE_PATH`（plist、launchd 用户环境、运行进程环境
均无该变量）。实际使用的状态目录配合默认 `<state>/worker.json` 通过新校验。

## 检查

- `test_device_service`：212 项通过，1 项跳过。
- `test_worker_registry`：3 项通过。
- 新增/修改的两项定向测试通过。
- GitHub 检查在 `9c500947` 上全部通过：`platform-contracts`（含全量平台测试与四个生成校验）
  和 `network-namespace-policy` 各两次，结论 success。
- 本地 `project_snapshot.py --check` 因当前 Python 环境缺 Pillow 无法计数测试，属环境限制；
  该检查已由 CI 在同一提交上通过。

## 跟进项（P3，不阻止合并）

1. `platform/tools/device_service.py:418` 的保留路径清单漏了 `previews`。`preview_service.py:724`
   会在 `<state>/previews/<id>/` 写证据。`--worker-state <state>/previews` 通过校验后，worker 写入
   会把该目录替换成同名 JSON 文件；若目录已存在则启动崩溃（`IsADirectoryError`）。基线也是
   同样行为，因此不是本轮的回归，但清单不完整。建议加入 `previews`，并用测试断言
   `platform/tools` 中出现的每个 `state_dir / "<name>"` 都在清单内（`worker.json` 除外）。
2. `device_service.py:13086` 的 `key.name == SERVICE_STATE_LOCK` 对任意目录都生效，
   `--worker-state /other/dir/.device-service.lock` 也会被拒；新增测试已把这一行为固定下来。
   建议改为只在解析后的父目录等于状态目录时按名字拒绝，其余情况交给 `resolve()` 与 inode 比较。
3. 配置错误以未捕获的 `ServiceError` traceback 退出（`serve.py` 启动处只捕获两类配置异常）。
   建议在启动路径上把状态码 400 的 `ServiceError` 转成 `parser.error` 的单行提示。

## 未覆盖项

- 物理硬件、完整来宾矩阵：NOT RUN，本轮不需要。
- 本机全量平台测试与四个生成校验：NOT RUN（缺少 Pillow），由 CI 在同提交覆盖。
- Node 合同脚本：未涉及前端改动，NOT RUN。
- 已被旧版本以错误配置启动、且锁 inode 已被替换的运行中实例：新校验只能阻止新启动，
  无法识别这种历史状态；需要重启或清理状态目录。
