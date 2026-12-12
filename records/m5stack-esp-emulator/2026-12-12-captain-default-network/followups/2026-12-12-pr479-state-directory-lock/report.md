# PR #479 第七轮复核修复与复验

基线为 `47665b9eb2f7704b19fe9c5c9b8e544b8170ced7`，修复为 `f77149053963e5c50408c8d145d756339d41cc5e`。在隔离端口和状态目录上执行 Device Service 与 Chromium 复验。

| 项目 | 基线 | 修复后 |
| --- | --- | --- |
| 两进程共享状态目录，各有独立 worker 状态文件 | 将 A 暂停在实例 ID 临时文件同步后，再启动 B。B 开始提供 HTTP，签发并确认一次回执。恢复 A 后，两进程返回不同 ID，磁盘上的 ID 被覆盖，重启后 B 的旧回执变成 409 | B 在 A 仍暂停时以 `device_service_state_locked` 退出，正式 ID 文件尚未发布。恢复 A 后取得 ID 和回执，杀死 A，再用同一状态目录重启，读取相同 ID，原回执仍为 HTTP 200 |
| 发布前留下的临时文件 | 在创建临时文件后、文件同步后、原子发布前三处发送 SIGKILL。三处各留一个临时文件，连续两次启动仍保留 | 三处各留一个临时文件，首次重启均移除，第二次重启 ID 稳定。发布后发送 SIGKILL，重启也保留已发布的 ID |
| Chain Captain Unit | 目录 HTTP 404，界面报 `unknown host` | 目录 HTTP 200，`units` 与 `hosts` 为空，连接面板显示「此设备暂无已确认接线的主机接口」。目录外 ID 仍返回 404 |

服务启动时先对固定的 `.device-service.lock` 执行非阻塞排他锁，然后打开持久状态。正常关闭完成后释放锁。进程被杀死后，由操作系统释放锁，锁文件保留供下次启动使用。worker 注册表保持现有的独立锁。实例 ID 清理只处理身份文件生成器留下的临时文件。只读检查两个常驻 Device Service 的 launchd 配置及启动脚本，确认实际目录不同。内部路径与 inode 检查记录留在本地。

## Chain Captain 抽测

原生 Flash SHA-256 为 `8b8555186cd4051eefb87859c5f6ab97813a3ef114295911e62af5bac723c4cb`。esp32sim 版本为 `97e7279cff7cd802bd469f2a207a80d252a8adba`，原生可执行文件 SHA-256 为 `ca0488030ea52abfb99fd10d3a02763d92911546d8d5f0b554a3ff37a8c0b5f3`。浏览器 WASM SHA-256 为 `5b87e421da63f2e40c9ad8f050f582b319259edecaf485e389c147fc3fc1be90`。

- 官方 UIFlow2 v2.5.5 在原生 Auto 路径启动。控制器记录 DHCP ACK 1、DNS 应答 2、NTP 应答 1，屏幕显示 `Wi-Fi Connected` 和 `Service Online`。同会话获取原始画面、串口和证据 ZIP。
- Opener 子标签继承记录，原标签的活跃租约维持一个。独立标签请求第二个租约返回 HTTP 429 和具体限制。
- 原地址失联且 30 秒租约到期后，别名收到匹配实例的 `200 released`，工作台清除记录。经别名启动和停止新会话，租约归零。
- 显式浏览器模式和 HTML 502、SIGSTOP、SIGKILL 三种 Auto 回退均产生 240×240 来宾帧。实测 SIGSTOP 约 6.46 秒，SIGKILL 约 1.59 秒。

[脱敏证据](evidence/summary.json)保留前后协议状态、来宾观察和产物哈希。凭据、内部状态路径、实例 ID、会话 ID 和配对码不进入公开归档。

## 检查与边界

- 定向 Device Service、HTTP、Unit 与 OpenAPI 测试合计 70 项通过。
- 首次全量有一个关停用例错误。该测试通过构造未完全初始化的服务验证关停流程。关停代码恢复资源存在性检查，44 项关停专项通过，保留首次失败输出。
- 修正版全量 `PYTHONPATH=platform/tools python3 -m unittest discover -s platform/tests -p 'test_*.py'` 输出 `Ran 2709 tests in 247.701s`，`OK (skipped=10)`。Node 版本 22.23.5。
- `npm --prefix platform/tests run test:contracts` 在 Node 22.23.5 下运行 39 个合同脚本，退出 0。
- `runtime_coverage.py --check`、`peripheral_catalog.py --check`、`qemu_profiles.py --check`、`project_snapshot.py --check` 和 `git diff --check` 均通过。
- OpenAPI 审计指纹 `3115b19da2709ca8b9f30737744806b311e4a262e6407343f5a7b9dfd46913ac`。 `check_pr_scope.py --base origin/main --head HEAD` 通过，PR 证据变更 48,564 字节。

隔离服务与验证标签页均已关闭。

NOT RUN 包括物理硬件和断电耐久、生产服务部署、完整来宾矩阵、云端账号绑定和代码下发、独立 Dedicated Worker 回收计数。
