# PR #478 工作台布局与合并候选独立复测报告

[PR #478](https://github.com/m5agent/m5stack-esp-emulator/pull/478) 的头为 `3d58f9e4303981fe64182018ee78941673dde017`，基准为 `27563559610d224a5f2fbedf0919acbf4389f48d`。GitHub CI 四项均通过，独立复测另执行 `git diff --check` 和 `platform/tools/check_pr_scope.py`。限制边界为指定的视口、设备及固件。

运行 `platform/tests/test_public_mobile_run_notice.mjs`，候选使用独立状态目录和控制凭据。恢复夹具使用服务签发的创建票据，并让浏览器的确认请求得到确定的待恢复响应。关闭候选进程用 SIGKILL。WASM 帧来自 Chain Captain 官方 UIFlow2 v2.5.5。独立浏览器脚本量取 DOM 并截图。使用实际选择器添加 Ultrasonic-I2C，再由 CoreS3 原生会话证实 PORT.A；停止前请求证据 ZIP，停止后确认已释放租约。

合并候选以锁定的 esp32sim `97e7279cff7cd802bd469f2a207a80d252a8adba` 运行。Chain Captain 工作台 Auto 创建原生会话，控制器读回关联完成、1 个 DHCP ACK 和 2 个 DNS 响应；240×240 设备帧识别出 Wi-Fi Connected 和 Service Online。NanoC6 使用仓库 `tests/firmware/c6_coex/run_service.py` 的 R1 合并镜像和 ELF，得到 4/4 ICMP 回应及同会话 pcap。CoreS3 原生启动具有 UART 引导标记和 320×240 来宾帧。候选目录计数为 45 / 41 / 40，对应设备、默认联网、官方镜像出站许可。证据以 [摘要](evidence/virtual-device.summary.json) 中的固件、运行时、帧和 ZIP 摘要绑定。

三次执行夹具问题保存在摘要中。串口解析修正为读取服务的 data 字段。CoreS3 启动重试使用明确的服务模式，首个单色帧作为早期观察单独保留，最终采到含 87 色的帧。实体硬件、物理 RF、全量运行矩阵和超声测距均未执行。此次复测交付不含源码补丁。
