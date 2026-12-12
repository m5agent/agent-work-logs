# 独立复审 P2 复现与验收

## 默认控制台

复审使用 USB Serial/JTAG 控制器写入 `REVIEW_USB_JTAG_APP_ONLY`，旧方案只从 UART0 填充默认流。按默认、UART0、USB 顺序，复审计数为 0、0、1。修复将两路近期相同完整行一一配对，保留源捕获及独有数据。不完整行通过定时或停止收尾写入默认流。

候选使用 ESP-IDF 5.5.5 独立夹具，应用调用 USB Serial/JTAG 驱动发送同一标记。显式配置该内容为 `ready_marker` 后，会话进入 running，证据的三路计数为 1、0、1。候选 #481 使用原锁定的运行时单独复验。候选 #482 的修订运行时也通过。两轮用同一夹具，各保留一次启动 banner。实际原版 UIFlow2 v2.5.5 会话默认、UART0、USB 各捕获一份 ROM banner 与早期 I²C 提示，显示六位 Access Code，并记录允许 MQTT TCP 1883。

## 网络取证和停止

复审用 36 个拒绝的 TCP SYN 触发样本上限。快速导出、停止、再读历史时只发布了 32 次拒绝和 0 条省略。运行时的计数已更新，待发送聚合仍在一秒合并窗口内。

候选独立夹具加入受限 STA，使用真实 lwIP socket 对合成 TEST-NET 地址的 TCP 443 发起 32 次连接。短暂等待后再发起 4 次并打印 `REVIEW_TCP_FINAL_36`。全部被拒绝。读取标记后，导出前的事件仍为 32 次、0 条省略。用 `GET /api/v1/sessions/{id}/evidence?include=manifest,serial,network` 证实 ZIP 完整。两条回归路径分别是先证据后停止和直接停止后回读。每条在 `DELETE /api/v1/sessions/{id}?purge=0` 后确认历史仍可读、Flash 已释放。后者特意把导出排在停止后，单独验证正常停机的 flush。

| 候选路径 | 导出与停机历史 | 完成标记至最终历史读取 |
| --- | --- | --- |
| 先导出 | `denied=36, omitted=4`，保留 32 条样本 | 57.6 ms |
| 直接停止 | `denied=36, omitted=4`，保留 32 条样本 | 35.9 ms |

第一个 ZIP 在 11.4 ms 内取得。私有有序控制请求把待发计数放在 ACK 前。平时继续按每秒合并。证据请求超时会报告控制错误，正常停止遇到控制错误时记录取证失败并继续回收。允许清单与 Flash 测量保持原样。需要回滚时，回退平台对应提交并恢复上一个运行时固定版本。

## 同路径复验与环境记录

- [CoreS3 启动菜单和 CDC runner](https://github.com/m5agent/m5stack-esp-emulator/blob/2869666779256a5c47a9de4ba8f63fdd69891764/tests/firmware/cores3_stock_repl/README.md) 通过同一来宾返回 `CORE_S3_MENU_REPL 42`、完整 4096 字节输出以及 `CDC_PASTE 42`。
- [NanoC6 R1 runner](https://github.com/m5agent/m5stack-esp-emulator/blob/2869666779256a5c47a9de4ba8f63fdd69891764/tests/firmware/c6_coex/README.md) 首轮误选归档中的早期镜像。串口报四次收发，目标与 DHCP router 判据不匹配。该轮保留 FAIL。改用复审所用、由原记录 SHA-256 核对的 R1 镜像及 ELF，保持 runner 与判据，确认四次 ICMP 收发、DHCP ACK 与 BLE ATT 往返。
- Actions 在运行时 fork 已启用，原工作流含 push 与 pull_request 触发器。此前其运行总数为零。分支上增加手动触发器后，成功提交 [精确 head 的 CI 运行](https://github.com/m5agent/esp32sim/actions/runs/48964336901)。
- 物理硬件、浏览器来宾、真实云下发及独立 P4 停机路径为 NOT RUN。保留的证据为摘要和原件 SHA-256，省略地址、设备标识、会话编号、控制凭据与实际 Access Code。

## 自动化结果

Node 22.23.5 下，平台 #481 全套通过 2700 项，跳过 11 项。
平台 #482 全套通过 2702 项，跳过 11 项。定向串口及 egress
回归、Node 合约、四项校验器、`git diff --check` 和 PR 范围检查均通过。
#481 首轮在已有网关交接测试的 spawn_error 子例遇到锁未释放。原定向测试及全套已复跑。

Rust 网络定向通过 16 项，release 工作区全套通过
2365 项，按 CI 参数过滤 38 项。
原生和 WASM Clippy、生产 WASM 构建及产物段检查通过。首轮 Rust 全套在 S31 ROM 测试报缺文件。使用 CI 脚本完整获取并检验 ROM 后重新执行。

```sh
PYTHONPATH=platform/tools python3 -m unittest discover -s platform/tests -p 'test_*.py'
npm --prefix platform/tests run test:contracts
cargo test --locked --release -p esp-soc net::
cargo test --locked --release --workspace -- --include-ignored --skip external_
cargo clippy --locked --workspace --all-targets -- -D warnings
cargo clippy --locked --release --target wasm32-unknown-unknown -p esp32sim-wasm --features jit-tests -- -D warnings
python3 platform/tools/check_pr_scope.py --base origin/main --head HEAD
```
