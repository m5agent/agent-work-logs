# PR #479 三项独立复核问题修复

日期 `2026-12-12`。仅在隔离候选实例验证。基线 `4ef5b7658faa5330e3f2cb352601d229747fb82d`，候选 `c26ddef7f44a2700e6e47806d8c54107ab9c08bf`。[复核报告](https://github.com/m5agent/agent-work-logs/blob/540b169fde88b2124e5f1978501099e12d8a7cfd/records/m5stack-esp-emulator/2026-12-12-captain-default-network/followups/2026-12-12-pr479-fallback-independent-recheck/report.md)

## 根因与修复

1. 普通原生会话的未确认创建请求只保留在旧页面。工作台现在在发送创建前记录服务、设备、所有者指纹和随机幂等标识。存储以 `sessionStorage` 为主，浏览历史也保存恢复标识。原始授权凭据由用户重新提供或由同源页面既有的凭据存储读取。设备服务复用分配锁和持久化收据，将标识绑定到实际控制凭据。恢复会返回同一会话，或封存尚未分配的请求。工作台核对会话并通过原有停止流程清理。存储均不可用时，工作台阻止原生创建。原生租约仍使用既有过期策略。
2. 上传计时原先覆盖整个传输和导入。候选版根据分块确认与校验进度维持 60 秒空闲上限，并从服务确认的偏移续传。导入使用独立的 120 秒截止时间。
3. 工作台原先把 HTML 502 当作 JSON 错误，旧的原生能力继续留在 Auto。现在创建前的 502、503、504 或无效 JSON 会让 Auto 重新评估可用运行方式。已提交的创建仍先恢复收据并核对租约。

## virtual-device validation

| 检查 | 基线结果 | 候选结果 |
| --- | --- | --- |
| 丢失已分配会话的收据并刷新 | `stop_pending` 消失，浏览器实际出帧，同时原有原生租约仍在运行 | 暂停服务并刷新后仍显示「重试停止」，Auto 和显式浏览器均不能启动。服务恢复后，原租约已结束且活动租约为零 |
| 100 KiB/s 上传原版固件 16,773,120 字节 | 120.009 秒中断，只确认 8,388,608 字节 | 164.163 秒传完，165.272 秒导入完成 |
| 精确 16 MiB 复测 | 原版下载文件差 4,096 字节达到 16 MiB | 末尾补齐擦除字节后的镜像以 100 KiB/s 在 164.223 秒上传完毕，165.374 秒导入成功，Flash SHA-256 相同 |
| 分块停滞和续传 | 整段上传受总截止时间约束 | 第二块停滞后 60.177 秒退出，重试从 4,194,304 字节续传并导入成功 |
| 连续两次启动，设备目录返回 HTML 502 | 两次无效 JSON，界面保留原生方式 | 首次清除服务能力并提示回退，第二次直接启动浏览器。两次均取得 240 × 240 帧 |
| 已连接后 SIGSTOP | 6.763 秒观察到 WASM 出帧 | 6.444 秒观察到 WASM 出帧，回退提示约 5.094 秒 |
| 已连接后 SIGKILL | 1.679 秒观察到 WASM 出帧 | 1.448 秒观察到 WASM 出帧，回退提示约 4 ms |
| 健康 Auto 和并发上限 | 独立复核已验证健康路径和上限 | 原生来宾显示 Wi-Fi Connected、Service Online，有配对码。DHCP ACK 1、DNS 2、NTP 1。第二个工作台显示 `maximum active sessions for chain-captain is 1` |
| 显式浏览器 | 独立复核已验证 | 同一原版镜像在 WASM 产生 240 × 240 帧，工作台没有自动回退提示 |

使用原版固件输入 SHA-256 `d2e554a207dc8cac003af65d1084151760d3a84eedbd47febba3c7ef029f41c6`。原生补齐 Flash 为 `8b8555186cd4051eefb87859c5f6ab97813a3ef114295911e62af5bac723c4cb`。原生和 WASM 运行时的源码版本均为 `97e7279cff7cd802bd469f2a207a80d252a8adba`。原生帧的 SHA-256 为 `fc3df00d1850e6020e5e103e97a090694e821b20322b3d95f5cf5a031601cfb3`。来宾串口采集到启动日志，联网证据来自同一会话的控制器 QOM 和设备帧。配对码、会话标识和端点仅留在私有证据中。

## 复现步骤

1. 为基线和候选分别启动 Device Service，使用独立状态目录和控制凭据，提供对应源码的工作台资产。选 Chain Captain、原版 UIFlow2、Auto。代理先把 `POST /api/v1/sessions` 转发给服务，收到 202 才扣留收据 35 秒。保持原工作台运行到 30 秒创建截止，然后刷新。候选在刷新期间用 SIGSTOP 暂停服务，检查「重试停止」和两个启动模式。恢复并重试停止，核对 `/api/v1/sessions`。基线刷新后启动 WASM，核对原原生租约仍为活跃，再清理两个运行实例。
2. 上传原版镜像。将每块等待时间设为 `chunk_bytes / (100 * 1024)`，然后代理转发给真实设备服务。停滞时只阻塞第二个分块 75 秒，验证 60 秒空闲截止。取消阻塞后使用同一文件重试，经 `GET /api/v1/artifact-uploads/{id}` 核对偏移后继续。
3. 让启动前的 `/api/v1/devices` 返回 HTML 502。记录连续两次点击、运行方式、提示和设备帧。还原代理后复验健康 Auto、显式浏览器、并发上限、SIGSTOP 和 SIGKILL。用 `/network`、`/qom`、`/serial`、`/frame.png?max_age_ms=0` 和 `/evidence` 取同一原生会话证据。各候选进程退出前，确认活动租约和可写 Flash 均已释放。关闭验证标签页。

在独立 HTTP 实例用轮换中的两个有效控制凭据检查封存边界。同一个凭据的延迟创建返回 `409 session_create_reconciled`。另一个有效凭据未命中该封存，探测请求因指定固件不存在返回 `404 unknown_firmware`。未认证的恢复返回 401。过期且无绑定的请求返回 `not_created`，该实例的会话数仍为零。

## 测试

Node `22.23.5`，Python `3.13.15`。定向 Python 53 项通过。独立的服务幂等合约在基线仍期望原始传输异常，与当时客户端返回的 `service_unreachable` 不符。已改为同时校验错误分类和原始异常，并纳入整套 Node 合约。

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

第一次全量执行 2,703 项，API 操作盘点发现 OpenAPI 指纹尚未同步。同步现有恢复操作的校验范围后，复跑 `Ran 2703 tests in 244.147s`、`OK (skipped=10)`。Node 合约 39 个脚本，退出码 0。四个验证器、diff 和 PR scope 均通过。Scope 的新增证据共 48,564 字节。

## 限制与回滚

NOT RUN 包括物理硬件、线上部署、完整来宾矩阵、UIFlow 账号绑定和云端代码下发。托管 UIFlow Preview 使用独立创建 API，本次刷新恢复只验证普通原生设备会话。约 5 秒的连接检查保持原值。需要回滚时在平台分支撤销本次提交并一起回滚工作台和 Device Service，保留旧服务能力协议。
