# PR #479 服务失联修正版独立复核

复核固定 head `4ef5b7658faa5330e3f2cb352601d229747fb82d`，base `8625f05da9f773eee2b310dafb075a540f759b0c`。从复核 worktree 导出工作台，使用私有状态目录与独立 Device Service。原生运行时为锁定的 esp32sim `97e7279cff7cd802bd469f2a207a80d252a8adba`。浏览器使用 Pages 构建固定的 esp32sim `e603ab27e56cf1d073d8498ef84672d172f6eea6`，与作者报告的 WASM 构建不同。两条路径使用同一 v2.5.5 原版 Chain Captain 输入，原生导入以擦除字节补齐 16 MiB。 [执行身份与证据哈希](evidence/summary.json)

## 发现

1. **P2 · 120 秒总截止误杀持续推进的上传。** 同一 16 MiB 镜像在 256 KiB/s 下于 66.66 秒进入 running。在 100 KiB/s 下服务健康检查仍成功，已确认 2 个 4 MiB 分块，但第 3 块传输中于 120.23 秒取消，未执行固件导入或会话创建。 建议把固件上传改为按收到数据进度续期的空闲超时并保留续传，固件导入使用独立截止。 [public-service.js:112](https://github.com/m5agent/m5stack-esp-emulator/blob/4ef5b7658faa5330e3f2cb352601d229747fb82d/platform/web/public-service.js#L112)
2. **P2 · 刷新页面遗失待回收租约。** 独立代理在服务接收创建且分配设备后暂缓收据。工作台进入 `stop_pending`。刷新后同一原生租约仍活跃，工作台没有重试控件且允许新的启动。复跑中点击开始获得实际 WASM 帧，此时同时存在 1 个原生租约和 1 个 WASM Worker。 常规租约 TTL 为 600 秒。建议让服务维护待确认租约，在分配后收到确认才转入正常租期，提供按幂等键查询和取消的接口，使刷新后能够恢复未完成的停止。 [public.js:2318](https://github.com/m5agent/m5stack-esp-emulator/blob/4ef5b7658faa5330e3f2cb352601d229747fb82d/platform/web/public.js#L2318) · [public.js:3685](https://github.com/m5agent/m5stack-esp-emulator/blob/4ef5b7658faa5330e3f2cb352601d229747fb82d/platform/web/public.js#L3685) · [public-session-controller.js:125](https://github.com/m5agent/m5stack-esp-emulator/blob/4ef5b7658faa5330e3f2cb352601d229747fb82d/platform/web/public-session-controller.js#L125)
3. **P2 · 反向代理返回 502 时，Auto 留在失效的原生路径。** 连接后给启动前的设备目录请求注入 HTML 502，两次启动均报无效 JSON，原生能力仍显示可用，没有原生分配，也没有 WASM。建议在创建前把网关 502/503/504 归类为服务不可达并清除缓存，保留已提交创建的收据恢复边界。 [public-service.js:4](https://github.com/m5agent/m5stack-esp-emulator/blob/4ef5b7658faa5330e3f2cb352601d229747fb82d/platform/web/public-service.js#L4) · [public-service.js:73](https://github.com/m5agent/m5stack-esp-emulator/blob/4ef5b7658faa5330e3f2cb352601d229747fb82d/platform/web/public-service.js#L73) · [public.js:2126](https://github.com/m5agent/m5stack-esp-emulator/blob/4ef5b7658faa5330e3f2cb352601d229747fb82d/platform/web/public.js#L2126)
4. **P3 · 两个 PR 的固定 head 冲突。** `git merge-tree --write-tree 4ef5b7658faa5330e3f2cb352601d229747fb82d 1bf25fb17ce97ecdf4cdb45e3383b880a66a5a35` 返回 1。`public.js` 的 Unit 查询异常分支应保留服务不可达时的缓存失效，也保留 #478 的面板错误提示。按合并后的源重新生成项目快照。 [public.js:2441](https://github.com/m5agent/m5stack-esp-emulator/blob/4ef5b7658faa5330e3f2cb352601d229747fb82d/platform/web/public.js#L2441) · [project-snapshot.md:1](https://github.com/m5agent/m5stack-esp-emulator/blob/4ef5b7658faa5330e3f2cb352601d229747fb82d/docs/project-snapshot.md#L1)

## Virtual-device validation

| 路径 | 结果 |
| --- | --- |
| 原生、服务进程 SIGSTOP | 回退提示 5.057 秒，WASM 首帧 6.400 秒。设备列表请求占 5.004 秒，固件下载在提示后完成。原生新增会话 0，停止后浏览器 Worker 0。 |
| 原生、服务进程 SIGKILL | 回退提示 0.061 秒，WASM 首帧 1.624 秒。原生新增会话 0，停止后浏览器 Worker 0。 |
| 健康 Auto | 单一原生会话，QOM 报告 link/radio up，DHCP ACK 1、DNS 应答 2、NTP 应答 1。240×240 来宾帧显示 Wi-Fi Connected、Service Online、UIFlow2 v2.5.5 及六位配对码。会话停止前导出 ZIP。 |
| 界面内重试停止 | 收据超时后没有 WASM Worker，开始按钮禁用。重试沿用同一租约，终态 stopped，可写 Flash 已释放，活跃会话 0。 |
| NET-09 | CoreS3 的 TCP 80 WebREPL EOF 归属明确，Chain Captain 的在线与配对码单列。 |
| 物理硬件 | NOT RUN。 |

作者的 17.773 秒同次采样时已观测到 WASM 帧。独立计时表明当前挂起路径的主要固定等待是 5 秒设备目录请求。5 秒作为远端默认可接受。若要降低本地等待，可在独立轻量探测上验证 2–3 秒，按远端服务保留 5 秒；启动就绪上限应另计 CDN 下载与 WASM 启动。 [作者报告](https://github.com/m5agent/agent-work-logs/blob/6c956a85259b1c9b48a81c3c849dee78693b7ec3/records/m5stack-esp-emulator/2026-12-12-captain-default-network/followups/2026-12-12-pr479-service-fallback/report.md) · [NET-09](https://github.com/m5agent/m5stack-esp-emulator/blob/4ef5b7658faa5330e3f2cb352601d229747fb82d/docs/runtime-model-gap-register.md#L50)

## 复现步骤

1. 在固定 head 用 `python3 platform/tools/build_public_site.py --output "$REVIEW_SITE" --base-path / --browser-runtime "$PINNED_WASM"` 导出浏览器。使用独立监听提供导出，并代理 `/api/v1` 至同一 head 的 `python3 platform/tools/serve.py "$REVIEW_PORT" --state-dir "$REVIEW_STATE" --api-token-file "$REVIEW_CONTROL_FILE"`。服务使用锁定的原生运行时和 ROM。
2. 在工作台连接服务，选择 Chain Captain 和原版 UIFlow2，保持 Auto。各轮启动前分别向测试服务进程发送 SIGSTOP 或 SIGKILL。从点击开始计时，分别记录回退提示和 240×240 首帧。停止后核对浏览器 Worker，并在恢复服务监听后核对会话数。
3. 健康 Auto 读取同一会话的 `/network`、`/qom`、`/frame.png`、`/serial` 与 `/evidence`。对照轮只延迟首个已成功分配的 `POST /api/v1/sessions` 响应 35 秒，等待 `stop_pending` 后分别执行页面内重试与刷新。
4. 选本地文件和服务运行。代理只限制 `/api/v1/artifact-uploads/{id}/chunks` 请求体，分别以 256 和 100 KiB/s 向服务转发，保留 API 响应状态和时间。使用同一 16 MiB 镜像和分块协议，校验失败时服务的健康端点仍正常。

## 回归与边界

- Node 22.23.5 的 `npm run --prefix platform/tests test:contracts` 通过。
- Python 3.13.15 的 `python3 -m unittest test_public_site test_uiflow_cloud_status test_uiflow_cloud_startup test_device_service_wifi_evidence test_device_service_network_execution` 通过 75 项。使用项目兼容依赖，4 项生成物校验、`git diff --check` 与 PR 范围均通过。
- 初次本地执行遇到测试模块名及 Pillow 路径问题，纠正后定向测试与快照校验通过。初次浏览器探针把与会话无关的 Unit 查询 404 视为连接失败，随后依据成功的设备目录与原生运行能力完成验证。另一次原生串口探针使用了服务不支持的通道名，使用 console 后取得串口证据。
- GitHub `platform-contracts` 与 `network-namespace-policy` 在复核 head 均通过。独立执行覆盖定向 Python 模块，未重新执行全平台 Python 套件。 [Platform contracts](https://github.com/m5agent/m5stack-esp-emulator/actions/runs/48918372209/job/150451031132) · [Network namespace policy](https://github.com/m5agent/m5stack-esp-emulator/actions/runs/48918376489/job/150451046738)
- 原生会话证据先于停止获取。复核测试的原生租约和浏览器 Worker 均已清理。未执行账号绑定、物理硬件或线上部署。

**裁决：修复后合并。**
