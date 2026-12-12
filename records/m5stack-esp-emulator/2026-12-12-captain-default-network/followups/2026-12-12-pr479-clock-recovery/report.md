# PR #479 原生租约恢复的时钟边界复验

基线 `e0f5334ee19504a224f702270b940e5f91288ad0`，候选 `1f90fe6b003b8cee1dc93677b79484f2ac7c473b`。[第四轮独立复核](https://github.com/m5agent/agent-work-logs/blob/70bbe90af9261ffdcb026ab6aafd422732153a94/records/m5stack-esp-emulator/2026-12-12-captain-default-network/followups/2026-12-12-pr479-fourth-independent-review/report.md)

客户端继续保留由服务地址定位的原生创建记录。旧格式记录中的本地期限不参与原生启动或清理判定。工作台只在收到服务确认的终态后清除记录。浏览器可运行兼容固件并提示原生会话可能仍在运行。切换服务时，舞台只显示当前服务的恢复状态。检测到 Web Locks 不可用时，兼容 Auto 会选 WASM。跟踪中的原生来宾失去联系后，本地启动可移除旧控制器的轮询，保留其恢复记录。

## Virtual-device validation

| 场景 | 基线 | 候选 |
| --- | --- | --- |
| 切断浏览器到服务的路径，前拨浏览器时钟一小时并刷新 | 未前拨时禁止开始，前拨后按钮解锁并能丢弃。独立 API 仍见一份活动租约 | 保留旧格式恢复记录，同服务的原生按钮仍禁用，丢弃入口不存在。Auto 和显式浏览器均出帧并提示原生来宾可能仍运行。独立 API 记录仍有约 508 秒租约 |
| 服务端按短租约回收，之后重新连接 | 见第四轮复核 | 续租到 30 秒后由服务停止，随后清理会话历史，普通 GET 返回 404，恢复请求返回 `200 released`。保持浏览器时钟前拨，重新连接后清除记录并启用原生入口 |
| 服务 A 断线后切换 B | 第四轮复核仍显示 A 的 `stop_pending` | 舞台从 `stop_pending` 恢复模型预览，隐藏重试停止，保留 A 的记录。B 的原生入口可用 |
| 禁用 Web Locks，选择 Auto | 原生路径报所有权错误 | 本地 WASM 出帧并提示缺少 Web Locks，原生创建请求为零。带旧记录时的保护也有 Node 合约 |
| 带 opener 的同源标签页 | 见第四轮复核 | 子标签页保留复制的恢复记录，同服务的原生入口禁用，原标签页保持运行，活动租约为 1 |

健康 Auto 在 Chain Captain 上获得 DHCP ACK 1、DNS 应答 2 和 NTP 应答 1，设备屏幕显示 `Wi-Fi Connected` 与 `Service Online`。串口采集启动标记。第二个 Auto 请求明确报 `maximum active sessions for chain-captain is 1`。已通过 HTML 502、SIGSTOP、SIGKILL 和显式浏览器的回归验证。

基线、候选和切换目标使用独立状态目录。代理限制浏览器路径的连通性并给 Chromium 文档注入 `Date.now` 偏移。服务端时钟和直接观测路径使用实际时间。向候选的真实活动记录加入旧版本的客户端期限字段，以验证升级后的恢复。使用正常 renew API 缩短原生租约，等待服务报告 `stopped` 和 `lease_active=false` 后清理历史。恢复时保留时钟偏移。Web Locks 用 Chromium 初始化脚本关闭。环境中的原生进程信号只发给测试实例。

官方固件 SHA-256 为 `d2e554a207dc8cac003af65d1084151760d3a84eedbd47febba3c7ef029f41c6`，补齐后的 Flash 为 `8b8555186cd4051eefb87859c5f6ab97813a3ef114295911e62af5bac723c4cb`。原生与浏览器运行时的源码提交为 `97e7279cff7cd802bd469f2a207a80d252a8adba`。原始 framebuffer、串口和租约状态留在私有证据目录。

另用已连接的标签页复验直接失联的路径。断线后在该标签页启动 WASM，原生租约仍活跃且记录仍在。恢复连接后清理原生租约，WASM 当时仍在运行。HTML 502、SIGSTOP 和 SIGKILL 到实际设备帧分别为 1.628、6.525 和 1.706 秒。

## 测试

Node `22.23.5`，Python `3.13.15`。定向 Python 240 项通过。全量 Python 输出 `Ran 2703 tests in 246.285s`、`OK (skipped=10)`。39 个 Node 合约脚本通过，包括模拟时钟、恢复后切换服务以及 Web Locks 缺失的断言。四个验证器、diff 检查和 PR scope 均通过。

```sh
PYTHONPATH=platform/tools python3 -m unittest discover -s platform/tests -p 'test_*.py'
npm run --prefix platform/tests test:contracts
python3 platform/tools/runtime_coverage.py --check
python3 platform/tools/peripheral_catalog.py --check
python3 platform/tools/qemu_profiles.py --check
python3 platform/tools/project_snapshot.py --check
git diff --check origin/main HEAD
python3 platform/tools/check_pr_scope.py --base origin/main --head HEAD
```

NOT RUN 包括物理硬件、线上部署、完整来宾矩阵、托管 Preview 恢复、云端账号绑定及代码下发。本轮未重复限速上传，上传实现未进入本次变更。
