# PR #479 默认联网独立复核

**修复后合并。** 同一 Chain Captain 官方镜像在基线 Auto 下启动浏览器 WASM，并显示 Wi-Fi Offline 和 Service Offline。候选 Auto 创建原生会话，关联成功，记录 DHCP ACK 1、DNS 应答 2、SNTP 应答 1。240×240 来宾帧显示 Wi-Fi Connected、Service Online 和六位 Access Code。屏幕证明来宾取得配对码。账号绑定和云端下发程序为 NOT RUN。所有来宾结果均为 virtual-device validation，物理硬件为 NOT RUN。

## 发现

1. **P2 · 已连接的服务失去响应后，Auto 无法回到浏览器。** 工作台与服务使用独立本机监听，连接成功后向测试服务进程发送 `SIGSTOP`，再从候选工作台点击「开始运行」。46 秒后仍停在已校验、正在启动的状态，无错误或浏览器帧。固件上传发生在创建会话之前，上传请求继承取消信号，没有截止时间。服务退出后，工作台显示 `network error: Failed to fetch`，并继续将 Auto 标成服务运行。同一工作台在无已连接服务的情况下仍能从 Auto 启动 WASM。建议给上传与导入请求设定截止时间，更新失效的服务目录，并仅在确认没有分配会话时允许 Auto 使用浏览器。 [路由](https://github.com/m5agent/m5stack-esp-emulator/blob/4190028f7bf62f55cfef6af1c96c7dca88b7e82e/platform/web/public.js#L275-L284) · [导入入口](https://github.com/m5agent/m5stack-esp-emulator/blob/4190028f7bf62f55cfef6af1c96c7dca88b7e82e/platform/web/public.js#L2243-L2249) · [上传请求](https://github.com/m5agent/m5stack-esp-emulator/blob/4190028f7bf62f55cfef6af1c96c7dca88b7e82e/platform/web/firmware-upload.js#L58-L69)
2. **P3 · NET-09 的 WebREPL 关闭归属出现歧义。** 新插入的 Chain Captain 段落位于 CoreS3 的 WebREPL 关闭现象和 TCP 80 原因之间。将 Chain Captain 段落移至 CoreS3 分析之后，或直接写明该关闭发生在 CoreS3 会话。 [NET-09](https://github.com/m5agent/m5stack-esp-emulator/blob/4190028f7bf62f55cfef6af1c96c7dca88b7e82e/docs/runtime-model-gap-register.md#L52-L59)

第二个工作台在 Chain Captain 每机型并发上限设为 1 时，收到 `maximum active sessions for chain-captain is 1`，界面退出启动状态。显式浏览器模式继续执行相同固定镜像并出帧。基线浏览器 Auto 会话计数为 0，候选显式浏览器也未创建额外原生租约。

## AtomU

从 M5Burner 下载 v0.1，重新计算原件和 4 MiB 补齐后的 SHA-256。两者与候选登记一致。对启动区域和 factory 应用分别计算摘要，完整结果在证据摘要中。同一镜像在基线得到 `denied: unrecognized_image`，候选 Auto 得到 `granted`。将最后一个 VFS 字节改成不同值且保持受保护区字节相同，候选返回 `denied: unrecognized_image`，出站策略为 `deny-all`。登记官版的匹配只产生 TCP 1883 MQTT 云出站权限。

## PR #478 合并关系

用 `git merge-tree --write-tree --messages` 在两个方向检查指定 head，得到相同树 `fe9233aff40f407bd195f9a35efb33e5944c170b`。两个共享文件自动合并。#478 改动设备选择器和 Unit 接线，#479 改动 Auto 启动选择，并以无附件作为 stock 快捷路径的条件。合并树通过入口及 Unit 装配契约。建议先修复并合入 #479，再基于更新的 main 重跑 #478 的选择器和已连 Unit 启动行为。 [PR #478](https://github.com/m5agent/m5stack-esp-emulator/pull/478)

## 复现入口

- 同一验证过的浏览器 WASM 与 ROM，分别提供基线导出和仅替换三个候选工作台资产的导出。启动两个独立服务，使用各自状态目录和授权文件。
- 选择 Chain Captain 与默认 Auto，点击运行。用 `GET /api/v1/sessions` 区分浏览器与服务。原生会话从 `/network`、`/serial`、`/frame.png?max_age_ms=0` 和 `/evidence` 收集同会话证据。
- 对失联复现，页面由另一独立监听继续提供，先连接已就绪的 API，再暂停其进程。以界面超时前状态、停止进程后的错误及原生租约数判断。保留浏览器证据与原生证据的独立哈希。
- 原生会话在导出证据后以 `DELETE /api/v1/sessions/{id}?purge=0` 停止。私有 ZIP 中的唯一标识、配对码、原始帧和环境路径不公开。

## 本地契约与 CI

- Node 22.23.5 运行 `npm run --prefix platform/tests test:contracts`。本机系统 Chrome 首轮停在 PWM 音频波形断言。切换到 Playwright 固定的 Chromium 后重跑整套并通过。
- Python 3.12.14 设置 `PYTHONPATH=platform/tests:platform/tools` 后运行 `python3 -m unittest test_device_service_esp32sim test_serve_api test_uiflow_cloud_startup`，104 项通过。同版本 `unittest discover -s platform/tests -p 'test_*.py'` 运行 2,702 项。默认 Node 26 拒绝 `--experimental-default-type=module`，造成四处断言失败，另有 11 项跳过。将三个相关测试方法改用 Node 22.23.5 重跑全部通过。
- `runtime_coverage.py --check`、`peripheral_catalog.py --check`、`qemu_profiles.py --check`、`project_snapshot.py --check`、`git diff --check` 和 PR scope 通过。
- 对应 head 的 `platform-contracts` 与 `network-namespace-policy` 均成功。 [平台契约](https://github.com/m5agent/m5stack-esp-emulator/actions/runs/48914410756/job/150437650461) · [网络策略](https://github.com/m5agent/m5stack-esp-emulator/actions/runs/48914404360/job/150437628450)

## 其余十台设备

候选工作台的十台均选中 Auto、参考固件与原生 STA。AtomU 和 NanoC6 从工作台启动。Atom EchoS3R、AtomS3R-CAM、AtomS3R-M12、AtomS3U、Basic v2.7、Dial、Nesso N1 和 Tab5 使用同一候选 API 对应的工作台固定下载 SHA-256，逐台原生启动。十台均创建会话且获得云授权，随后停止。除 Tab5 外，九台均读到链路已连接、DHCP ACK 1、DNS 应答 2 和 SNTP 应答 1。Tab5 的 P4/Hosted 路径返回帧与云授权，Wi-Fi 计数不适用。云授权状态表示策略已准入，十台的账号绑定和云端下发均为 NOT RUN。
