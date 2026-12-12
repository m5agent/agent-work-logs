# PR #479 第五轮独立复核

基线 `e0f5334ee19504a224f702270b940e5f91288ad0`，候选 `1f90fe6b003b8cee1dc93677b79484f2ac7c473b`。在两份独立检出中导出网站，使用同一 Chain Captain 原版 UIFlow2 v2.5.5 固件。浏览器时钟通过每个文档的 `Date.now()` 偏移控制，服务时钟使用宿主时间。每个候选服务使用单独的持久化目录和控制凭据。源码范围为两个版本间的 diff。

## 阻断项

1. **P2 · 首次启动时浏览器时钟前拨会留下不可立即回收的记录。** 在健康服务和空记录下前拨一小时，首次创建和后续 reconcile 都返回 `400 invalid_request`，服务报告零活动租约。恢复正确时钟并刷新、重连后，原记录保持 `stop_pending`，显式原生启动仍被禁用。记录中的原过期时间要等服务时钟进入 600 秒接受窗口。后拨一小时则先返回 410，重试停止后由 `not_created` 回收。建议由服务签发创建标识的时限，或对已确定拒绝的首次请求提供明确的无分配回执，同时继续保留结果不确定的请求。[public-run-recovery.js](https://github.com/m5agent/m5stack-esp-emulator/blob/1f90fe6b003b8cee1dc93677b79484f2ac7c473b/platform/web/public-run-recovery.js#L6-L10) · [device_service_create_recovery.py](https://github.com/m5agent/m5stack-esp-emulator/blob/1f90fe6b003b8cee1dc93677b79484f2ac7c473b/platform/tools/device_service_create_recovery.py#L106-L120)
2. **P2 · 同一后端经第二个地址可以绕过同页的待恢复门槛。** 保持第一个地址的活动租约，让其暂不可达，以同一浏览器标签连接第二个地址。两个地址转发到同一个服务进程和 journal，该设备允许两个租约。原生 Auto 又成功启动，后端同时报告两个相同固件的活动租约。建议按服务确认的稳定恢复域标识建立门槛，保留原地址供恢复请求使用。[public.js](https://github.com/m5agent/m5stack-esp-emulator/blob/1f90fe6b003b8cee1dc93677b79484f2ac7c473b/platform/web/public.js#L1894-L1905) · [原生启动门槛](https://github.com/m5agent/m5stack-esp-emulator/blob/1f90fe6b003b8cee1dc93677b79484f2ac7c473b/platform/web/public.js#L2400-L2414)
3. **P2 · 轮换并退役原凭据后，旧记录无法解锁。** 停止真实租约，保留工作台恢复记录，通过 SIGHUP 完成轮换。新凭据可以读取设备目录和零活动租约，原凭据返回 401，重连或重试停止仍在发送 reconcile 前提示输入原凭据。建议让服务按稳定控制主体或迁移凭据校验原尝试，并在可证明时向新凭据返回仅终态的回执。[public.js](https://github.com/m5agent/m5stack-esp-emulator/blob/1f90fe6b003b8cee1dc93677b79484f2ac7c473b/platform/web/public.js#L1942-L1956)

## 后续项

- **P3 · 旧版单记录格式从 opener 复制后，父页停止仍不足以解除子页。** 子页的重试一直提示另一标签页仍在管理，直到父页关闭。数组格式通过 Web Locks 在父页停止后可恢复。建议为旧版继承记录提供只读终态查询，保持活跃父页的停止保护。[public-run-recovery.js](https://github.com/m5agent/m5stack-esp-emulator/blob/1f90fe6b003b8cee1dc93677b79484f2ac7c473b/platform/web/public-run-recovery.js#L23-L35) · [旧版保护](https://github.com/m5agent/m5stack-esp-emulator/blob/1f90fe6b003b8cee1dc93677b79484f2ac7c473b/platform/web/public-run-recovery.js#L64-L75)
- **P3 · 回退提示在服务切换和确认释放后仍保留。** 候选在断线后启动 WASM，切换独立服务后舞台已回到 `model`，重试按钮已隐藏。回到原服务并取得 `released` 后记录已消失，页面仍显示上次原生会话可能运行。建议将回退提示与当前服务和恢复记录绑定，在切换或终态回执到达时刷新。[public.js](https://github.com/m5agent/m5stack-esp-emulator/blob/1f90fe6b003b8cee1dc93677b79484f2ac7c473b/platform/web/public.js#L1963-L1967) · [回退提示写入](https://github.com/m5agent/m5stack-esp-emulator/blob/1f90fe6b003b8cee1dc93677b79484f2ac7c473b/platform/web/public.js#L2179-L2185)

## Virtual-device validation

- 基线先运行原生来宾，阻断浏览器至服务的 API 请求后，将浏览器时钟后拨一小时，确认 `stop_pending`。再前拨一小时，确认 Discard 清除恢复记录且服务仍有一个活动租约。
- 候选使用同一个真实旧记录和活动租约，分别前拨及后拨一小时。显式原生启动一直禁用，Auto WASM 取得 240 × 240 来宾帧及恢复提示。连接独立服务 B 后舞台、按钮与启动能力刷新。停止原租约并重新连接后，候选收到 `released`、清除记录并重新启用原生启动。
- 对原创建记录注入 JSON 404，分别在租约仍活跃和已停止时确认记录保留。恢复原路由后 `released` 清除记录。服务在旧租约已经停止后以空状态目录实际重启，原路由的 `not_created` 终态清除记录。404 缺少绑定或终态信息。
- 健康 Auto 从原生服务取得真实来宾帧和 ESP ROM 串口启动标记，网络端点报告 `esp32sim-sta` 配置与云端允许列表授权。开启带 opener 的现代子页时父页保持运行，子页原生启动禁用。并发容量控制返回 `maximum active sessions for chain-captain is 1` 且未遗留记录。
- 浏览器缺少 Web Locks、显式浏览器模式、已连接后的 HTML 502、SIGSTOP、SIGKILL 都取得 240 × 240 来宾帧，停止后观察到 Worker 数从 1 到 0。HTML 502 在预检路径上验证。对已经派发创建的额外 502 抽查保留了恢复记录，自动回退有意止于创建前。
- Node 22.23.5 的 39 个浏览器合约脚本通过。Python 3.13.15 的 `test_device_service.py` 执行 207 项，跳过 1 项，退出 0。两版的 diff 检查通过。该 head 的 [platform-contracts](https://github.com/m5agent/m5stack-esp-emulator/actions/runs/48932071868/job/150496510829) 和 [network-namespace-policy](https://github.com/m5agent/m5stack-esp-emulator/actions/runs/48932071868/job/150496510522) 均通过。

固件、运行时、导出与帧的哈希见 [脱敏观察摘要](evidence/summary.json)。物理硬件、实际云账号绑定及完整设备来宾矩阵为 NOT RUN。候选进程与浏览器已关闭，原生会话已停止。PR 分支、合并状态和部署未改动。
