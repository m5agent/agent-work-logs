# PR #479 第六轮复核修复与复验

## 验证范围

基线为 `f9e106636103fafbd334844c94767b4425ff1aaf`，修复为 `47665b9eb2f7704b19fe9c5c9b8e544b8170ced7`。使用隔离 Device Service 和 Chromium，测试服务各自持有状态目录与控制凭据。原生和浏览器分别执行 Chain Captain 官方 UIFlow2 v2.5.5。

## 复现步骤与结果

| 项目 | 基线 | 修复后 |
| --- | --- | --- |
| 原地址失联、别名仍在线 | 在原地址启动，续约为 30 秒。断开原地址后等服务报告零活跃租约。别名 API 返回 `200 released`，工作台仍访问旧路由，记录保留并禁止原生启动 | 别名目录和回执的实例 ID 都匹配。工作台通过别名收到终态，清除记录并启用原生。经别名重新启动得到一个活跃租约，停止后归零 |
| 首次写入中断 | 在独占创建正式文件之后、写入 UUID 之前向测试进程注入 SIGKILL。退出 137，留下零字节文件，重启报 `workbench instance identity unavailable` 并退出 | 在临时文件写入并同步后、发布前注入 SIGKILL，正式文件未出现。重启 HTTP 200 并写入有效 UUID。旧零字节状态目录也能重启，后续重启 ID 不变。并发启动被同一状态目录锁拒绝 |
| 实例 ID 输入格式 | 数组传给准备和恢复接口，均得 HTTP 409 | 畸形 ID 返回 400，格式正确但不匹配的 ID 返回 409 |
| Bearer 与无 Bearer 配置 | OpenAPI 操作继承全局 Bearer 声明 | 规范描述两种工作台模式和 Reviewer 的鉴权要求。隔离无 Bearer 服务实测工作台准备 201、恢复 200，Reviewer 请求 503。配置 Bearer 后，凭据缺失或无效返回 401 |

修复采用已连接服务目录中的实例 ID 决定恢复请求走哪个地址，沿用响应实例检查和标签页所有权。服务在同一目录写入、同步并原子替换实例 ID 文件，最终同步目录。状态目录锁序列化发布。如果回滚至上一个版本，重新连接旧地址可以按原路径恢复，且有效的实例 ID 文件格式相同。

## Chain Captain 抽测

官方固件原生 Flash SHA-256 为 `8b8555186cd4051eefb87859c5f6ab97813a3ef114295911e62af5bac723c4cb`。esp32sim 版本为 `97e7279cff7cd802bd469f2a207a80d252a8adba`。原生可执行文件 SHA-256 为 `ca0488030ea52abfb99fd10d3a02763d92911546d8d5f0b554a3ff37a8c0b5f3`，浏览器 WASM SHA-256 为 `5b87e421da63f2e40c9ad8f050f582b319259edecaf485e389c147fc3fc1be90`。

- 原生 Auto 通过 `esp32sim-sta` 记录 DHCP ACK 1、DNS 回复 2、NTP 回复 1，屏幕可见 `Wi-Fi Connected`、`Service Online`、`UIFlow2 v2.5.5`。同会话串口可见 `ESP-ROM:esp32s3-20210327`，停止前导出了证据 ZIP。
- 带 opener 的子页继承恢复记录和控制凭据，在原标签页运行时停在 `stop_pending`，租约保持一个。独立标签页请求第二个租约收到 HTTP 429 与具体上限提示。
- 显式浏览器模式输出 240×240 帧。HTML 502、SIGSTOP 和 SIGKILL 均触发 Auto 浏览器回退并输出帧。有效测量从点击启动并进入 loading 起算，SIGSTOP 约 6.10 秒，SIGKILL 约 1.09 秒。

哈希与协议摘要见[脱敏证据](evidence/summary.json)。测试凭据、实例及会话标识、配对码均已删除。

## 检查与边界

- `python3 -m unittest test_device_service -k workbench` 和 `python3 -m unittest test_serve_api.ServeCreateRecoveryApiTests` 合计 5 项通过。两项定向 Node 脚本通过。
- 全量 `PYTHONPATH=platform/tools python3 -m unittest discover -s platform/tests -p 'test_*.py'` 输出 `Ran 2707 tests in 246.368s`，`OK (skipped=10)`。执行环境使用 Node 22.23.5。
- `npm --prefix platform/tests run test:contracts` 在 Node 22.23.5 下完成 39 个合同脚本。
- `runtime_coverage.py --check`、`peripheral_catalog.py --check`、`qemu_profiles.py --check`、`project_snapshot.py --check` 以及 OpenAPI 合同测试通过。审计指纹为 `e1e24d815680bffa68a17f4660e154f836b922a5cca82b1b3ba742e4a7ff2c80`。
- `git diff --check` 和 `check_pr_scope.py --base origin/main --head HEAD` 通过，PR 证据改动为 48,564 字节。

验证完成后停止了隔离服务，并关闭了验证标签页。

NOT RUN 包括物理硬件和射频测量、生产服务部署、完整来宾矩阵、云端账号绑定和代码下发、独立浏览器 Worker 回收测量。
