# PR #479 服务失联处理

原工作台记住已连接服务的设备能力。启动上传请求没有截止时间，进程挂起时页面
可以一直等候。连接中断后，即使上传失败，Auto 仍选择缓存中的原生能力。
修复采用五秒服务检查与两分钟整段固件上传及导入截止，并沿用现有的 30 秒
会话创建收据截止。请求由浏览器 AbortController 中止。发生服务传输故障时撤销
工作台的服务能力。只有在没有发送原生创建请求且浏览器可启动同一镜像时，
Auto 才降级。已发送创建请求而结果不确定时停在「重试停止」。重试复用同一幂等键
恢复本次请求的会话，然后导出证据、停止并保留会话历史。

NET-09 已明确 CoreS3 会话的 WebREPL TCP 80 关闭归属。Chain Captain 的记录移到
CoreS3 分析之后。

## Virtual-device validation

每轮都从工作台选择 Chain Captain 原版 UIFlow2 v2.5.5。两组运行使用相同的
ROM、WASM 和原生运行时资产，工作台与受控服务监听分离。基线来自原 PR head，
候选只替换本轮 Web 变更资产。输入固件、原生导入摘要与运行时身份见
[执行证据](evidence/summary.json)。

| 对照 | 观测 |
| --- | --- |
| 基线，服务进程 SIGSTOP | 46 秒仍停在“已校验，正在启动”，无出帧或错误 |
| 基线，随后的 SIGKILL | Failed to fetch，Auto 仍显示原生服务 |
| 候选，服务进程 SIGSTOP | 17.8 秒时已观察到回退提示与 240×240 WASM 帧，恢复服务后核对原生会话数为 0 |
| 候选，服务进程 SIGKILL | 约 0.11 秒观测到回退提示，2.78 秒时已出帧，增加原生会话 0 |
| 候选，健康 Auto | 关联、DHCP ACK 1、DNS 应答 2、SNTP 应答 1，原版屏幕显示 Service Online 并收到六位配对码 |
| 候选，并发上限 1 | 清楚显示 `maximum active sessions for chain-captain is 1`，可再次发起启动 |
| 候选，显式浏览器 | 使用同一固件在 WASM 出帧，无故障回退提示 |
| 候选，服务已分配且代理延迟创建回复 35 秒 | 页面进入 stop_pending，禁用再次启动，无自动回退。点击重试停止后原租约结束，新增租约为 0 |

## 复现

1. 从平台候选启动独立 Device Service，并用独立监听提供同版本工作台资产和转发
   API。用控制凭据连接服务，在工作台保留 Auto。使用 `kill -STOP <owned-pid>`
   令测试服务停止响应，点击开始运行，记录提示、耗时和帧。恢复后读取
   `GET /api/v1/sessions`。再对已停止其所有来宾的候选进程发送 SIGKILL。
2. 健康服务下运行原版固件，读取 `/api/v1/sessions/{id}/network`、
   `/frame.png?max_age_ms=0`、`/evidence` 和 `/qom?path=/machine/soc/wifi&property=dhcp_acks`。
   第二个工作台对同型号尝试启动，核对并发错误。停止原生后单独运行显式浏览器模式。
3. 让转发监听暂缓已成功分配的 `POST /api/v1/sessions` 响应。浏览器超时后检查
   当时只有一个活动会话，确认未自动切换浏览器。点击「重试停止」后复核会话
   标识集合不变，所有租约终态均为 stopped，且可写 Flash 已释放。

上传和导入截止由 Node 合约模拟。现场验证服务健康检查，以及实际发生分配后
创建收据超时与恢复。未执行物理硬件、线上部署、UIFlow 账号绑定及云端下发。

## 检查结果

- Node 22.23.5，Python 3.13.15。定向 Python 测试 112 项通过。
- `PYTHONPATH=platform/tools python3 -m unittest discover -s platform/tests -p 'test_*.py'`，2702 项，跳过 10 项，耗时 255.700s。
- `npm run --prefix platform/tests test:contracts` 通过。新增合约覆盖挂起的健康检查、已断开的服务、挂起的上传、挂起的导入及创建收据超时后用同键清理。
- `runtime_coverage.py --check`、`peripheral_catalog.py --check`、`qemu_profiles.py --check`、`project_snapshot.py --check`、`git diff --check` 与 `check_pr_scope.py --base origin/main --head HEAD` 均通过。
