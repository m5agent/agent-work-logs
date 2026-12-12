# PR #479 第八轮独立复核

基线为 `47665b9eb2f7704b19fe9c5c9b8e544b8170ced7`，候选为 `f77149053963e5c50408c8d145d756339d41cc5e`。全部执行使用独立状态目录和服务端口。功能结果标记为 virtual-device validation。

## P2 · 合并阻断

服务在 [.device-service.lock](https://github.com/m5agent/m5stack-esp-emulator/blob/f77149053963e5c50408c8d145d756339d41cc5e/platform/tools/device_service.py#L13025) 上持有排他锁。现有 worker 持久化以 [os.replace](https://github.com/m5agent/m5stack-esp-emulator/blob/f77149053963e5c50408c8d145d756339d41cc5e/platform/tools/worker_registry.py#L158) 更新配置指定的路径。两者可以指向同一个文件。

复现先用基线和 `--worker-state <state>/.device-service.lock` 启动，再正常退出，产生合法的历史 worker 状态。候选用同一配置启动，worker 写入替换目录项，锁留在旧 inode。启动第二个候选，指向同一 `--state-dir` 和另一个 worker 文件。两个进程的 `GET /api/v1/devices` 均返回 200，读取到相同的服务实例 ID，worker API 返回不同的 PID。另一个控制使用 `--worker-state <state>/.device-service`，基线正常启动，候选退出并报告 `worker_state_locked`，因为 worker 派生锁也叫 `.device-service.lock`。

建议在启动前保留固定的服务锁位置，并检查解析后的 worker 文件及其派生锁路径是否冲突。对旧配置提供迁移或清楚的启动错误。用同一份旧目录、不同 worker 路径的两个进程补回归。

## 复验

- 独立复现第七轮错误。暂停第一次启动的身份临时文件写入，再以独立 worker 文件启动第二个进程。基线两个进程返回不同的实例 ID，重启后先前签发的回执由 200 变为 409。候选在身份发布前拒绝第二个进程。SIGKILL 后重启保持原 ID，原回执仍为 200。SIGINT 正常退出且释放锁。
- 在身份临时文件 fsync 后发送 SIGKILL。基线重启仍有一个临时文件，候选清理为零，保留不匹配清理规则的文件。注入 `EOPNOTSUPP` 时，候选在读取身份或 worker 状态前退出。实际常驻目录使用本地 APFS。
- 两份终态历史副本各启动两次。生成的工作台实例 ID、inode 和修改时间在第二次启动保持一致，会话清单与观察历史可读。隔离 launchd KeepAlive 在 SIGKILL 后拉起新 PID，保留实例 ID 和锁 inode，卸载后释放锁。
- 定向 Python 276 项通过。全量 Python 2,709 项执行，11 项跳过，其余通过。Node 22.23.5 的 39 个合同脚本、四个生成校验、diff whitespace 和 PR scope 通过。初次定向 Python 缺 Pillow，首次 Node 缺 Playwright。安装标准依赖后的复验通过。本地克隆的默认引用落后，第一次 PR scope 以过旧的基线触发大小上限。使用 GitHub 当前 main 的完整提交后通过。GitHub 的 `platform-contracts` 与 `network-namespace-policy` 均通过。

- Chain Captain 的 Unit 目录为 HTTP 200，工作台显示正常空状态。未知机型返回 404。CoreS3 的 Unit 面板继续显示 3 个接口。
- Chain Captain 原版 UIFlow2 v2.5.5 经工作台 Auto 创建原生租约。同会话得到 DHCP ACK 1、DNS 应答 2、NTP 应答 1、ROM 串口标记和 240×240 的 Wi-Fi Connected / Service Online 画面。导出证据 ZIP 后通过工作台正常关闭。Opener 子标签保留待恢复记录和原租约，独立标签申请第二租约返回 429。原地址失联、租约到期后，别名返回 200 released 并清除浏览器待恢复记录。
- 显式浏览器模式及 HTML 502、SIGSTOP、SIGKILL 的 Auto 回退均显示 240×240 来宾帧，停止后 CDP 确认 Worker 从 1 降至 0。浏览器使用候选导出器允许的源码构建 e603ab27，原生使用锁定的 97e7279c。两通道的哈希和观察见[脱敏证据](evidence/summary.json)。
- 原生 esp32sim 子进程的打开文件中没有服务状态锁。保持该子进程存活并对父进程发送 SIGKILL，新服务获得锁，读回同一个实例 ID 和标记为 interrupted 的旧会话。随后清理子进程。
- 首次浏览器复验在已通过原生上线、Opener 和租约上限检查后，因复核脚本读取未公开的 TTL 字段中断。复验改用公开的租约剩余时间字段。首次浏览器回退探针使用 innerText 读取折叠的固件详情，随后以 textContent 核对了每条路径的固件哈希。

物理硬件、常驻部署、完整来宾矩阵和真实不支持 flock 的文件系统均为 NOT RUN。

结论为阻止合并，直至 worker 状态文件及其派生锁无法替换或占用服务独占锁。
