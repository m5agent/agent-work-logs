# CoreS3 原厂菜单 USB REPL 复审

复审对象是 [esp32sim #58](https://github.com/m5agent/esp32sim/pull/58) 和
[平台 #452](https://github.com/m5agent/m5stack-esp-emulator/pull/452)。使用官方
UIFlow2 v2.5.5 CoreS3 原版合并镜像，SHA-256
`60441fe0dc16ab08865ad3cb4f83bd246a6efae61536103bd915109786bd3833`。
通过原生 Device Service 建立独立会话。所有设备结果均为 **virtual-device validation**。

## 实现与故障

Device Service 通过运行时私有控制 socket 调用 USB 主机。主机负责枚举和控制线，
CDC bulk IN 与 OUT 通过虚拟 USB 链路进入 ESP32-S3 OTG 控制器和来宾的 CDC-ACM
端点。触摸走板级 FT5x06 报告路径。USB Serial/JTAG、默认 UART 与 USB OTG CDC
各自保留读取游标。

原读取请求尝试接收八个 USB 包。如果整包已经接收并应答、后续包一直 NAK，
超时会取消整次请求，包括已应答的数据。定向回归在旧实现得到 0 字节，
逐包完成读取后得到 64 字节。原 PR 同固件复测中，MicroPython 横幅缺前缀，
4 KiB 响应只保留 39 个尾部载荷字节。修正版本三次均收到完整 MicroPython 横幅，
一次长交换取得全部 4096 字节并通过多行粘贴。

菜单切换时还有独立的轮询边界。延迟一秒轮询的三次复验中，横幅前的 traceback
在 `run_until_complete` 路径行缺字。第二次触摸后立即开始轮询的对照读到
`File "asyncio/core.py", line 1, in run_until_complete`。普通服务在
`transfer` 以外不安排 CDC bulk IN。该观察不确定来宾缓冲中的具体丢弃位置。

## 同会话复验

- 三次 CoreS3 冷启动均通过 `APP. RUN → RUN (ONCE)`。两次触摸坐标为
  `(161,52)` 和 `(95,192)`。FT5x06 报告读取依次为 `1 → 3 → 5`，实际菜单
  帧为 320 × 240，显示 `Ver: UIFLOW2 V2.5.5` 和 `RUN (ONCE)`。
- CDC 描述符为 `303a:811a`，bulk IN `0x82`、bulk OUT `0x02`。读取到
  `>>>` 后，来宾输出 `CORE_S3_MENU_REPL 42` 和新提示符。长输出 SHA-256
  为 `929b11f47a02202e710632002203f7ea8dd3c1bc51ef818e59b6a3cd1dc2d5dc`。
  多行粘贴得 `CDC_PASTE 42`。断开后传输返回 HTTP 409。
- 默认联网会话观察到一次 DHCP ACK。来宾自身返回 `CORE_S3_IPV4 True True`，
  云端权限为 `granted`。Core2 官方 UIFlow2 v2.5.5 的 UART 编程会话收到
  `CORE2_UART_REVIEW 42`。首次提交在启动阶段返回 HTTP 409，补齐 running
  等待和执行 ID 后的独立会话通过。
- 原有会话 API 拒绝无控制凭据的输入（HTTP 401）。允许 `input.write` 与
  `serial.read` 的 ACL 可在会话内枚举并读取。尝试写入返回
  `403 runtime_acl_denied`，拒绝的操作为 `serial.write`。服务与它启动的
  运行时共检查到一个监听端口，属于原服务。
- 停机前校验 ZIP 成员的长度及 SHA-256，停机后仍能读取 CDC 历史。
  各已验证会话均释放了 worker lease 和可写 Flash。

## 检查命令

```sh
cargo test --release --workspace --locked -- --include-ignored --skip external_
cargo clippy --locked --workspace --all-targets -- -D warnings
cargo clippy --locked --release --target wasm32-unknown-unknown -p esp32sim-wasm --features jit-tests -- -D warnings
PYTHONPATH=platform/tools python -m unittest discover -s platform/tests -p 'test_*.py'
npm run --prefix platform/tests test:contracts
python platform/tools/runtime_coverage.py --check
python platform/tools/peripheral_catalog.py --check
python platform/tools/qemu_profiles.py --check
python platform/tools/project_snapshot.py --check
python platform/tools/check_pr_scope.py --base "$BASE" --head HEAD
git diff --check
```

固件复现用平台的 [CoreS3 夹具](https://github.com/m5agent/m5stack-esp-emulator/blob/c4f500d20133649b435d552695e46b72b059eb7c/tests/firmware/cores3_stock_repl/README.md)。
[脱敏摘要](evidence/summary.json)保留串口与 ZIP 哈希、会话固件和运行时身份。
真机、浏览器 WASM 来宾、完整原厂应用及常驻部署均为 **NOT RUN**。

## 初次复审门禁

原 PR 复现用运行时 `056cfcfa91bae0913aae136fa75857e1d2d86751`，二进制 SHA-256
`401a0c429af6366b4b42baa6e0c2e87082aef3b4d2471f3f7f66151fbdfc83d5`。
修正后的复验用运行时 `749cf177e5aa29dfed4850b74ac1aada5bff910b`，
二进制 SHA-256 `94495607ae5ea99cb83e2d4311bce0e43946745c1b7bebef7e7fadfc2719e9e0`。
Python 3.12.14、Node 20.20.2、Rust 1.100.1。Rust release 通过 2,324 项，
过滤 37 项。原生和 WASM Clippy 均退出 0。原生检查有 Cargo 清单已有的
`unused_dependencies` 警告。平台套件 2,674 项通过、11 项跳过，
Node 合同、四项验证器、PR scope 和 diff 检查通过。#452 的当前评审提交
`c4f500d20133649b435d552695e46b72b059eb7c` 四项 GitHub 检查均通过。

本节记录初次评审基线。跨仓库合并状态在后续执行中补记。

## C6 合并后的复验

运行时基线为 `380d20b2f7be3b78f7cd0f404779c021e4029cd3`，平台基线为
`037b1dd6bc7819f5aa92bbd8709e4c9f77d97418`。合并平台文档冲突时保留 C6
台账条目，重新生成项目快照。变基后的运行时 `f78e21c2210421ff2f7326837137abd413af7516`
用同一 ROM 和平台补丁重建，二进制 SHA-256
`99715b95d88eae6daef60593a9c1cddd85ca1e7712b433e363b91097e05b9067`。
独立启动三次均通过短命令。跨多包的 171 字节粘贴得 `CDC_PASTE 42`，
4096 字节响应散列一致。默认会话得 `CORE_S3_IPV4 True True` 和 `granted`。
Core2 得 `CORE2_UART_REVIEW 42`。ACL 及单一服务监听结果重复通过。

Rust release 通过 2,326 项，过滤 37 项。原生和 WASM Clippy 均通过。
平台首轮环境实际调用 Node 26，四项因旧 Node 参数被移除而失败。使用单独安装、
核验归档哈希的 Node 20.20.2 重跑，2,674 项通过、11 项跳过，Node 合同通过。
覆盖、外设目录、profile、项目快照、PR scope 与空白检查通过。

运行时以合并提交 `7c361c21eafba82c2786ec2bcb8fad868fcfbfe4` 合入。
其源码树与通过验证的 `f78e21c2` 相同，里程碑
`m5-milestone-cores3-stock-repl-20261210` 已回读到该提交。

锁定合并 SHA 后，通过平台提交 `d41ff19c1dada6cd42cac24a9bcbafa2405a985a`
重建运行时，二进制 SHA-256
`02e61783fbdb7e9ad6f0458d7d8990115cc2d49979785527746b7990ee0f6fdd`。
该二进制再次从原版菜单取得 `CORE_S3_MENU_REPL 42`，4 KiB 响应散列一致，
多行粘贴得 `CDC_PASTE 42`。设备服务定向测试 55 项和四项验证器通过。

平台提交通过四项 GitHub 检查后合入，合并提交为
`b3799f0261e54890d58b2ac3cb4e88dc23d6f536`。读回主线与通过 CI 的提交
源码树一致，运行时锁的 `ref` 和 `commit` 均为 `7c361c21eafba82c2786ec2bcb8fad868fcfbfe4`。
[最终 GitHub 检查](https://github.com/m5agent/m5stack-esp-emulator/pull/452/checks)。
