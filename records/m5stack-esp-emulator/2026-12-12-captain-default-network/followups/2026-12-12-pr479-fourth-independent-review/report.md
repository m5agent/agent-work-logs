# PR #479 第四轮独立复核

基线 `c26ddef7f44a2700e6e47806d8c54107ab9c08bf`，候选 `e0f5334ee19504a224f702270b940e5f91288ad0`。独立候选和基线各自从源码启动，切换测试使用单独的服务和状态目录。反向代理提供静态站、模拟 HTTP 故障和指定短租约。执行时使用独立浏览器上下文和本地校验过的官方镜像。[PR #479](https://github.com/m5agent/m5stack-esp-emulator/pull/479)

## Findings

1. **P2 · 浏览器时钟前拨可丢弃仍占用的原生租约。** 工作台保存 `Date.now() + workbench_lease_remaining_ms`，刷新后用可调整的 `Date.now()` 判定完成。Chain Captain Auto 启动后，仅断开浏览器到服务的路径。第一次刷新显示停止结果未确认，Start 被禁用。将浏览器壁钟前拨一小时并刷新后，Start 解锁并可丢弃记录。通过独立的服务 API 观察到旧来宾仍占用租约，服务回执还剩 594801 毫秒。点击丢弃清空了恢复记录。将新原生会话和永久丢弃继续绑定到服务确认的终态。允许离线浏览器运行时保留原服务记录，并将时间估计用于展示。加入时钟跳变和服务清理延迟用例。[保存截止时间](https://github.com/m5agent/m5stack-esp-emulator/blob/e0f5334ee19504a224f702270b940e5f91288ad0/platform/web/public.js#L1910-L1916) · [过期判定](https://github.com/m5agent/m5stack-esp-emulator/blob/e0f5334ee19504a224f702270b940e5f91288ad0/platform/web/public-run-recovery.js#L60-L62)
2. **P3 · 切换服务后沿用旧服务的停止结果提示。** A 失联且已有待恢复会话时，连接 B 后 Start 已可用，随后也能在 B 启动原生来宾。启动前主舞台仍显示 A 的 `stop_pending` 和重试停止提示。按当前服务渲染恢复状态，切换后刷新主舞台状态。[服务切换](https://github.com/m5agent/m5stack-esp-emulator/blob/e0f5334ee19504a224f702270b940e5f91288ad0/platform/web/public.js#L2514-L2529)
3. **P3 · Web Locks 缺失时 Auto 以错误结束。** 在 Chromium 禁用 `navigator.locks` 后，Auto 选择原生路径，显示无法验证标签页所有权，服务创建数为零。将 Web Locks 可用性纳入 Auto 原生准入，使具备同镜像浏览器运行条件的会话能够回退，并保留对现有待恢复记录的所有权检查。[Web Lock 前置条件](https://github.com/m5agent/m5stack-esp-emulator/blob/e0f5334ee19504a224f702270b940e5f91288ad0/platform/web/public-run-recovery.js#L64-L75) · [原生启动](https://github.com/m5agent/m5stack-esp-emulator/blob/e0f5334ee19504a224f702270b940e5f91288ad0/platform/web/public.js#L2386-L2390)

## Virtual-device validation

正式固件 SHA-256 为 `d2e554a207dc8cac003af65d1084151760d3a84eedbd47febba3c7ef029f41c6`，原生补齐后的 Flash 为 `8b8555186cd4051eefb87859c5f6ab97813a3ef114295911e62af5bac723c4cb`。原生 esp32sim 提交为 `97e7279cff7cd802bd469f2a207a80d252a8adba`，二进制 SHA-256 为 `ca0488030ea52abfb99fd10d3a02763d92911546d8d5f0b554a3ff37a8c0b5f3`。严格导出器校验的独立浏览器运行时提交为 `e603ab27e56cf1d073d8498ef84672d172f6eea6`，WASM SHA-256 为 `8db166c9c3a9ac7baf7ee215c0246914bd99781e2fd5b8f7801ae513f9630644`。

- 健康 Auto 创建一个原生来宾并输出 240 × 240 帧。串口出现启动标记，画面显示 Wi-Fi Connected 和 Service Online，QOM 记录 DHCP ACK 1、DNS 2、NTP 1。候选配置单设备最多一个租约，第二个 Auto 请求显示明确容量错误。
- 同源 opener 在基线使活动租约从一变为零。候选仅删除子标签页复制的恢复记录，原租约保持运行。借助 Chromium 冻结拥有锁的标签页后，同浏览器会话的两个竞争标签页也没有停止原来宾。渲染进程崩溃使浏览器锁从一变为零。恢复崩溃前的标签页存储后，恢复操作取得锁并停止唯一活动来宾。
- 创建者的活动回执为 `bound`，停止且释放后回执为 `200 released`。已配置的另一个控制凭据对同一创建键在两阶段均只得到 `not_created` 和空会话标识。
- A 失联后输入 B。基线把输入框改回 A 并阻止启动，候选保留 A 的记录并在 B 成功启动。


- 服务在短租约经过后停止来宾并释放租约。清理历史后，历史 GET 返回 404。基线仍返回绑定到原会话的恢复回执，候选浏览器实收 `200 released` 并清除本地记录。候选失联期间在该已释放租约到期后也恢复 Start。
- 预先连接的 Auto 分别在设备清单返回 HTML 502、服务进程 SIGSTOP 和 SIGKILL 时回退到浏览器。到实际帧约 1.981、7.651 和 2.534 秒，三个场景均发出一次清单查询、无原生创建请求。显式浏览器模式无服务查询或创建请求。四个场景都读回同一固件 SHA-256，输出同一帧 SHA-256，专用 Worker 数由 0 升到 1，停止后为 0。关闭 Web Locks 后显式浏览器模式也成功输出帧。

## Tests

    PYTHONPATH=platform/tools python3 -m unittest discover -s platform/tests -p 'test_device_service.py'
    PYTHONPATH=platform/tools:platform/tests python3 -m unittest test_serve_api test_device_api_sweep_inventory test_public_site
    npm run --prefix platform/tests test:contracts
    python3 platform/tools/project_snapshot.py --check
    git diff --check c26ddef7..e0f5334e
    python3 platform/tools/check_pr_scope.py --base origin/main --head HEAD

Node 22.23.5 的 39 个合约脚本通过。Python 3.13.15 的 Device Service 测试运行 207 项，跳过 1 项。API、库存与公开站点共 44 项通过。项目快照、diff 和范围检查通过。首次使用系统默认 Node 26 时，公开站点测试的三个调用因 Node 不再识别旧 CLI 参数而失败。随后以 Node 22 运行通过。GitHub 的 `platform-contracts` 和 `network-namespace-policy` 对候选提交均通过。[候选 CI](https://github.com/m5agent/m5stack-esp-emulator/actions/runs/48928560046)

最初的探测存在夹具错误，包含跨浏览器上下文比较 Web Locks、断言未定义的停止原因、在折叠面板直接操作选择框，以及过早触发回退。后续在相同提交运行修正的探测，原始失败日志归入私有证据。

物理硬件、完整运行矩阵和部署为 `NOT RUN`。本轮未重复 16 MiB 限速上传，本次审查增量没有变更上传模块。

**Verdict · 阻止合并。** 修正 P2 后重测时钟前拨期间的活动租约。
