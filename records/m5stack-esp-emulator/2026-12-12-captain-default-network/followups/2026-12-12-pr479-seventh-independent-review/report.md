# PR #479 第七轮独立复核

基线 `f9e106636103fafbd334844c94767b4425ff1aaf`，候选 `47665b9eb2f7704b19fe9c5c9b8e544b8170ced7`。复核只以本轮变更中的 P2 及以上问题和既有验证路径的回归作为合并阻断条件。普通会话端点的授权由 [issue #480](https://github.com/m5agent/m5stack-esp-emulator/issues/480) 跟踪。

## 发现

1. **P2 · 阻断** [device_service_create_recovery.py:78](https://github.com/m5agent/m5stack-esp-emulator/blob/47665b9eb2f7704b19fe9c5c9b8e544b8170ced7/platform/tools/device_service_create_recovery.py#L78)。两个隔离服务使用同一个新建状态目录和各自的 `--worker-state` 路径。候选可以覆盖同一目录已经发布的 ID。初次启动时暂停进程 A 在身份文件内容 fsync 之后。启动 B，读取其目录 ID，申请凭据并确认回执为 HTTP 200。恢复 A，两个目录返回不同 ID，磁盘记录从 B 的 ID 变成 A 的 ID。顺序停止两进程后重启，B 已签发的回执返回 HTTP 409。基线的相同文件同步点位于独占创建正式文件之后，两进程读取相同 ID，重启后回执仍是 HTTP 200。建议以同一个服务状态目录中的固定锁文件持有进程生命周期锁，覆盖身份初始化、恢复日志和会话状态；独立保留 worker 文件锁兼容已有配置。
2. **P3 · 后续** [device_service_create_recovery.py:72](https://github.com/m5agent/m5stack-esp-emulator/blob/47665b9eb2f7704b19fe9c5c9b8e544b8170ced7/platform/tools/device_service_create_recovery.py#L72)。在发布前的三个位置注入 SIGKILL，每次在状态目录留下一个私有临时文件。随后两次正常启动都没有回收它。建议在持有固定状态目录锁时清理本实现创建的临时文件。
3. **P3 · 后续** [unit_runtime.py:396](https://github.com/m5agent/m5stack-esp-emulator/blob/47665b9eb2f7704b19fe9c5c9b8e544b8170ced7/platform/tools/unit_runtime.py#L396)。两版本连接工作台时，Chain Captain 的 Unit inventory 请求均返回 HTTP 404，界面显示 `unknown host: chain-captain`。原生启动成功。建议为已知但没有可用 Unit 的设备提供空目录，界面仍保留真实目录错误。

## 虚拟设备验证

- 基线在正式文件创建之后、首次写入之前收到 SIGKILL。留下零字节 ID 文件，基线无法重启。候选迁移此目录成功。
- 候选在临时文件创建后、文件 fsync 后、rename 前后、目录 fsync 前后分别收到 SIGKILL。每个位置后两次重启均能读取合法且稳定的 UUIDv4。成功 rename 后保持原 UUID。
- macOS 26.5.1 launchd 使用生产状态布局的隔离副本。复制了 worker 状态和旧锁文件、顶层目录结构与 SQLite 备份，跳过进程绑定的会话载荷。默认同目录并发启动被拒绝。SIGKILL 后 launchd 拉起成功，ID 和锁文件 inode 一致。
- 两版本从原地址启动官方 Chain Captain UIFlow2。将创建请求的最长租约设为 30 秒，在浏览器阻断原地址。等待自然到期后，别名真实 HTTP API 都返回 `200 released` 且零活跃租约。基线工作台继续查询旧地址，保留记录并显示 `stop_pending`。候选从别名查询，删除记录并显示 `stopped`。
- 子标签经同实例别名查询时保留 `stop_pending`，原标签的活跃租约仍为一。独立标签收到 per-device HTTP 429。连接另一真实进程时，工作台保留待恢复记录，直接向该进程查询得到 409。匹配目录配合错实例回执的浏览器控制也保留了记录。畸形实例 ID 返回 400，配置凭据后缺失凭据返回 401。
- 候选经别名重新以 Auto 启动原生 Chain Captain。帧显示 `Wi-Fi Connected`、`Service Online` 和 `UIFlow2 v2.5.5`；UART 返回 `ESP-ROM:esp32s3-20210327`。同会话 Wi-Fi QOM 控制器计数为 DHCP ACK 1、DNS 应答 2、NTP 应答 1。在导出 ZIP 之后，通过工作台停止并确认零活跃租约。
- 显式浏览器模式、HTML 502、SIGSTOP、SIGKILL 均在 Chromium 中产生 240×240 来宾帧。每次 Stop 后 CDP 确认专用 Worker 消失。

[分执行通道的运行时、输入和输出哈希](evidence/summary.json)

## 检查与边界

`python3 -m unittest test_device_service test_serve_api` 235 项，通过；`python3 -m unittest test_device_api_sweep_inventory test_docs_current_state_contract` 9 项，通过；Node 22.23.5 下 `npm --prefix platform/tests run test:contracts` 39 个脚本，通过。4 个生成检查、diff whitespace 与 PR scope 检查通过。候选 CI 的 `platform-contracts` 和 `network-namespace-policy` 均通过。

初次本地检查缺少 Pillow，通过提供 CI 依赖重新运行。第一次原生遥测探针查询了不含包计数的 `/network` 摘要，超时后重新运行并通过 `/machine/soc/wifi` QOM 读取来宾计数，同时获取证据 ZIP。浏览器使用复核源码允许的已锁定 WASM 构建；原生复用按提交和 SHA-256 验证的预构建运行时。物理硬件、断电耐久、云端账号绑定和完整矩阵均为 NOT RUN。

结论为阻止合并，直至同一状态目录的并发启动无法替换已发布实例 ID。
