# PR #479 第八轮复核修复与复验

前一提交为 `f77149053963e5c50408c8d145d756339d41cc5e`，修复为 `9c5009475883b31f936ab52ee633b31231e616c2`。第八轮独立复核记录了自定义 worker 状态覆盖服务锁的配置，以及 worker 派生锁与服务锁重名时的启动失败。[独立复核](https://github.com/m5agent/agent-work-logs/blob/3616af6bb4fb93b538e7543e5c8cedc9f8c268f5/records/m5stack-esp-emulator/2026-12-12-captain-default-network/followups/2026-12-12-pr479-eighth-independent-review/report.md)

Device Service 在打开 `.device-service.lock` 前解析 worker 状态文件和由 WorkerRegistry 派生的锁文件。检查保留的文件和目录、符号链接、已有 inode 别名及大小写变体。冲突时给出需要更换 `--worker-state` 的启动错误。正常自定义路径继续使用两个独立的锁。

## 两进程复验

使用隔离状态目录和端口启动带正常自定义 worker 状态文件的服务，再让三个进程分别尝试使用同一服务状态目录。

| 第二个进程的 worker 配置 | 实测 |
| --- | --- |
| `<state>/.device-service.lock` | 退出 1，提示 worker 状态文件与保留路径冲突 |
| `<state>/.device-service` | 退出 1，提示派生 worker 锁与保留路径冲突 |
| 同目录的另一个正常 worker 文件 | 退出 1，提示状态目录已由另一 Device Service 持有 |

三次尝试后，首进程设备目录仍返回 HTTP 200，实例 ID 和锁 inode 保持不变。另有测试覆盖冲突配置在首次启动时立即退出、别名与大小写检查、环境变量配置及正常锁在 SIGKILL 后可重新获取。

只读核对两个常驻 Device Service 的 launchd plist 和引用脚本，也查询了 launchd 中的 worker 路径变量。两项均未覆盖默认 worker 文件，各自使用状态目录内的 `worker.json` 和 `worker.json.lock`。绝对路径保存在本地核对记录。

## Chain Captain Auto 冒烟

同一隔离服务使用正常自定义 worker 路径，工作台 Auto 启动一次官方 UIFlow2 v2.5.5 原生会话。控制器记录 DHCP ACK 1、DNS 应答 2、NTP 应答 1。屏幕显示 `Wi-Fi Connected` 和 `Service Online`。同会话保存画面、串口及 ZIP，随后从工作台停止，活跃租约归零。

原生 Flash SHA-256 为 `8b8555186cd4051eefb87859c5f6ab97813a3ef114295911e62af5bac723c4cb`，esp32sim 提交为 `97e7279cff7cd802bd469f2a207a80d252a8adba`，原生程序 SHA-256 为 `ca0488030ea52abfb99fd10d3a02763d92911546d8d5f0b554a3ff37a8c0b5f3`。[画面、串口和协议摘要](evidence/summary.json)

## 检查与边界

- 定向 Python 涵盖 Device Service 路径冲突、WorkerRegistry、HTTP 和会话关停，75 项通过。
- Node 22.23.5 下，全量 `PYTHONPATH=platform/tools python3 -m unittest discover -s platform/tests -p 'test_*.py'` 输出 `Ran 2710 tests in 252.192s` 和 `OK (skipped=10)`。
- Node 22.23.5 下 `npm --prefix platform/tests run test:contracts` 执行 39 个合同脚本，退出 0。
- `runtime_coverage.py --check`、`peripheral_catalog.py --check`、`qemu_profiles.py --check`、`project_snapshot.py --check`、`git diff --check` 和 `check_pr_scope.py --base origin/main --head HEAD` 通过。

候选进程和验证标签页均关闭。

NOT RUN 包括物理硬件及断电耐久、生产部署、完整来宾矩阵、其他浏览器故障场景的来宾复验、云端账号绑定与代码下发。
