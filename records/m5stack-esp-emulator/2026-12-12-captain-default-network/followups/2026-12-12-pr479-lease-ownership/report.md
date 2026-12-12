# PR #479 原生会话释放与跨标签页恢复复验

基线 `c26ddef7f44a2700e6e47806d8c54107ab9c08bf`，候选 `e0f5334ee19504a224f702270b940e5f91288ad0`。[独立复核报告](https://github.com/m5agent/agent-work-logs/blob/2c22edd5964d22c5648136dbff08939cfe3b59b9/records/m5stack-esp-emulator/2026-12-12-captain-default-network/followups/2026-12-12-pr479-third-independent-review/report.md)

恢复端点在确认工作台租约已释放后返回 `released`，包括原会话历史已清理的情况。工作台按服务地址保存恢复记录。服务端将对应租约的续期限制在初始租约上限内，浏览器从服务回执保存租约剩余时间对应的截止。截止过去后该记录不再阻止启动，界面可主动丢弃该记录。无会话回执且服务不可达时，同一服务的创建仍需等待确认。浏览器用按创建标识散列命名的 Web Lock 判定原标签页是否仍持有该创建。OpenAPI 区分 Reviewer 和工作台键，API 审计清单与其指纹同步。

## Virtual-device validation

| 场景 | 基线 | 候选 |
| --- | --- | --- |
| 原生租约缩短为 30 秒并清理历史 | `stopped` 和 `lease_active=false`，普通会话 GET 返回 404。刷新后仍阻止 Auto 和浏览器启动 | 同样出现 404，恢复请求返回 `200 released`，会话标识为空。刷新后清除记录并恢复启动 |
| 旧服务失联后切换地址 | 旧地址覆盖新地址，仍锁定启动 | 旧记录保留。另一个隔离服务可连接并在 Auto 启动原生来宾 |
| 服务失联且已确认期限届满 | 遗留记录继续阻止启动 | 短租约回执确认期限并在期限结束后刷新，启动可用，「丢弃过期会话记录」清除存储 |
| 带 opener 的同源标签页 | 自动停止原标签页的健康会话，活动租约从 1 到 0 | 子标签页移除自己的副本，原租约保持 1。独立标签页没有复制记录，原租约仍在运行 |
| 延迟 35 秒返回已分配的原生收据 | 见上一轮复核 | 刷新后服务暂停时 Auto 和浏览器均被禁用，恢复后重试停止，活动租约为 0 |
| 精确 16 MiB，100 KiB/s | 见上一轮复核 | 164.180 秒上传完成，165.410 秒导入成功。停滞在 60.186 秒退出，从 4 MiB 续传成功 |
| 创建前目录返回 HTML 502 | 见上一轮复核 | 首次显示回退并有 240 × 240 帧，第二次直接本地运行并出帧 |

健康 Auto 的同一原生来宾有 DHCP ACK 1、DNS 2、NTP 1，设备帧显示 `Wi-Fi Connected`、`Service Online`。串口记录到启动标记。显式浏览器运行同一固件并正常出帧。服务进程 SIGSTOP 和 SIGKILL 后，分别在 6.738 秒和 1.724 秒出帧。第二个 Auto 请求清楚报告设备租约上限 1。原生运行时和浏览器运行时的提交均为 `97e7279cff7cd802bd469f2a207a80d252a8adba`。官方固件 SHA-256 为 `d2e554a207dc8cac003af65d1084151760d3a84eedbd47febba3c7ef029f41c6`。原生补齐后的 Flash SHA-256 为 `8b8555186cd4051eefb87859c5f6ab97813a3ef114295911e62af5bac723c4cb`。

基线、候选和切换目标分别使用隔离的 Device Service 状态，反向代理只对测试路由注入时序或错误。缩短活动租约使用正常的 renew 请求，等待服务记录 `stopped` 后执行 purge，再刷新工作台。切换测试暂停原服务进程，输入另一个服务地址并启动来宾。同源 `window.open` 明确保留 opener，独立标签页由浏览器分别打开。限速代理按每个分块字节数等待确认；挂起测试只延迟第二块。原始截图、会话标识、配对码及完整响应收于私有证据目录。

## 测试

Node `22.23.5`，Python `3.13.15`。定向 Python 240 项通过。完整 Python 输出 `Ran 2703 tests in 242.339s`、`OK (skipped=10)`。首次 Node 全量失败于触控清理测试的模拟环境缺少恢复查询。补齐夹具后，39 个 Node 合约脚本全部通过，退出码 0。最终补丁只调整该 Node 夹具，运行源码与 Python 全量和来宾验证一致。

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

四个验证器、diff 检查和 PR scope 全部通过。关闭候选服务和标签页后检查了监听端口。

NOT RUN 包括物理硬件、线上部署、完整来宾矩阵、托管 Preview 恢复以及 UIFlow 云端账号绑定和代码下发。需要回滚时回滚平台工作台和服务端协议代码到同一版本。
