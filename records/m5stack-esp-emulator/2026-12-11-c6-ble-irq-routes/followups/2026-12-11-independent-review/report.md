## RFPLL 与固件行为

独立核对 ESP-IDF v5.5.5 C6 PHY 库，SHA-256 为
`fdba95c59c03560620c399f43a72a16230a8ab6fced172f3103ac6a29c36f43a`。
`rf_init+0xbe` 调用 `rfpll_chgp_cal`。后者通过模拟 I²C1
`0x600AF804` 向 `0x62:0x0F` 依序清 bit 6、清 bit 5、置 bit 5，
每 20 µs 读取 `0x62:0x0E[7]`，最多轮询 100 次。完成后读同一返回字节的
`[4:0]` 作为 trim 输入。模型的 `0x04800e62` 保留选择字 `0x0e62` 与 bit 26，
读回数据字节为 `0x80`，完成位为 1，busy、写方向和 trim 为 0。公开 I²C1
头文件未定义 bit 26 的语义。20 µs 取自软件轮询间隔，实际完成时间待芯片测量。
[PHY 库](https://github.com/espressif/esp-phy-lib/tree/59c1234e929212aec0fdda75769b759951235536/esp32c6)
· [I²C1 寄存器](https://github.com/espressif/esp-idf/blob/v5.5.5/components/soc/esp32c6/register/soc/i2c_ana_mst_reg.h)

`esp32c6/src/periph.rs:261` 将新握手与 ROM 的 `0x62:0x00/0x07`
握手独立跟踪，复用 `esp32c6/src/soc.rs:42` 的完整 RFPLL 模型范围。
只要公共 RF 初始化执行此校准，PHY 就期待完成位。该协议适用于 Wi-Fi
启动。BLE-off 继续采用现有模型。首版候选 `1f94c2b9` 在 BLE-off
调度校准时未满足 `cli/tests/cosim.rs:530` 的模拟 DHCP 4,271 ms
时间断言。这个历史 FAIL 属于宿主集成测试，单凭断言无法确定实际 DHCP
时间。平台缺口登记保留 BLE-off 完成语义和 SDIO TOKEN1/DHCP 时序复验。

## 阴性中断证据

重算四个样本的九份诊断轨迹。NanoC6 固定控制器、MeshCore Unit C6L、
NanoC6 Wi-Fi/BLE coex 和 Tab5 官方 ESP-Hosted 2.12.6 均向源 5、6、9、10
的映射寄存器各写零一次。每份日志同时记录源 4 和 7 的非零映射。
ESP32-C6 TRM v1.2 §10.3.3.3 定义零映射为禁用，CPU enable 以 CPU line
编号寻址。四路没有相应 CPU line。所保留轨迹对 enable 的原始写入覆盖有限。
[ESP32-C6 TRM](https://www.espressif.com/sites/default/files/documentation/esp32-c6_technical_reference_manual_en.pdf#page=384)
· [ESP-IDF 源枚举](https://github.com/espressif/esp-idf/blob/v5.5.5/components/soc/esp32c6/include/soc/interrupts.h)

- 源 5。固定 C6 controller 库的 `r_ble_phy_init` 和 DTM `dtm_hal_isrInit` 均向中断分配器传入源 4。需要能路由源 5 的 PHY 或 BB 原厂样本。
- 源 6。固定库未定位已用 NMI handler。需要绑定芯片版本与中断入口的厂商镜像。
- 源 9。库有 `0x600A8520`、`0x600A851C[17]` 和 `0x600A8534` 的 compare/清除实现，样本轨迹未发生这些访问。已观察到的 LP RTC ISR 注册在源 7。
- 源 10。固定控制器的 CCM 路径启动 DMA 后轮询 `0x600A94C0[0]`，加密样本读到完成值 1。需要启用安全单元 IRQ 的镜像，验证完成、服务和清除顺序。

四路的正向 ISR、屏蔽负控仍为 `NOT RUN`，模型缺口为 `OPEN`。

## 复现命令

用锁定的原生运行时和 ROM 启动隔离 Device Service，在平台根目录执行
`tests/firmware/c6_coex/run_service.py` 的 `coex` 和 `no-ble` 两个模式，
以原版例程的合并镜像和对应 ELF 为输入。对 coex 固件的会话启动参数追加
`--debug mmio`，从同一个证据 ZIP 的 stderr 提取 `0x600AF804` 的
`0x05200f62` 写入和第一次在 `0x420de67a` 的读回，同时核对来宾
ICMP 与 ATT。附加日志参数不改变运行时二进制或固件。

用 `tests/firmware/nanoc6_ble_link/run_service.py` 对固定镜像分别传
`--encryption test-bond` 和 `--encryption mismatch`。用
`tests/firmware/tab5_hosted_ble/run_service.py --hold-seconds 60` 在官方
2.12.6 sidecar 上连接并两次读取特征值。Tab5 默认 Wi-Fi 会话省略
`ble` 和 `network`，用 UIFlow2 v2.5.5 作为 `uiflow-live` 的
`base_firmware_id`，用 `expected_base_sha256` 锁定归一化基底。
通过 UART REPL 验证 `network.WLAN.isconnected()` 与模拟 AP 的 DNS
应答。记录 C6 的 `WLAN over SDIO` 启动标记和串口断言检查。

Fork 运行 `cargo clippy --locked --workspace --all-targets -- -D warnings`、
`cargo clippy --locked --release --target wasm32-unknown-unknown -p
esp32sim-wasm --features jit-tests -- -D warnings` 和
`cargo test --locked --release --workspace -- --include-ignored --skip external_`。
macOS arm64，Cargo 1.100.1，构建并行度 4。
平台使用 Python 3.13.15、Node 22.23.5，执行
`PYTHONPATH=platform/tools python3 -m unittest discover -s platform/tests -p 'test_*.py'`、
`npm run --prefix platform/tests test:contracts` 和四项生成契约的 `--check`，
再执行 `git diff --check` 与 `check_pr_scope.py`。

## 历史失败保留

首版 fork 候选的 BLE-off 固定时间断言为 `FAIL`，当前 release 套件
复验该夹具为 `PASS`。首次独立 Tab5 Wi-Fi 请求使用了与
`uiflow-live` 冲突的 `firmware_id`。HTTP 409
`program_mode_firmware_conflict` 发生于会话创建，来宾未启动。修正后用
固件基底字段单独创建新会话，首轮请求保留在记录中。

## 重排后虚拟设备结果

开始时基线为 fork `0a4a25b7` / 平台 `bba5fab3`。
[Tab5 ISP fork PR #69](https://github.com/m5agent/esp32sim/pull/69) 与
[平台 PR #469](https://github.com/m5agent/m5stack-esp-emulator/pull/469)
先行合并后，将两条候选重排到 `08dfde83` / `2ad258b0`。
Fork range-diff 确认 C6 补丁等价。解决平台验证台账的并列条目冲突，
保留两条证据并重新生成快照。下表使用新候选 `14db11cb` / `6474871d`。

| 场景 | 观测 |
| --- | --- |
| NanoC6 coex | 同一证据 ZIP 包含校准启动写入、首次 `0x04800e62` 读回、4/4 ping 与 ATT `00` |
| NanoC6 coex BLE-off | 无虚拟 BLE 数据。Wi-Fi 4/4，独立 CLI 对照保留原校准超时 |
| NanoC6 匹配 LTK | 控制器 DMA 与首包 MIC 通过。加密 ATT 读回 `Hello World says Neil` |
| NanoC6 错 LTK | 首帧 CCM DMA MIC 失败，来宾原因 `0x3D` 断开并恢复广播 |
| Tab5 官方 2.12.6 | 同一连接两个 ATT 值为 `00`，间隔 60.300 来宾秒 |
| Tab5 默认 UIFlow2 Wi-Fi | C6 2.0.13 输出 `WLAN over SDIO`。1 个 DHCP ACK，来宾连接与 DNS 查询通过。P4 和 C6 串口均无断言，C6 校准超时 1 次 |

每次运行先取证据 ZIP，再用 `purge=0` 停止会话并回读租约和可变 Flash 释放。
固件、ROM、运行时、ZIP 和其他输出 SHA-256 见 [会话摘要](evidence/rebased-device-service-summary.json)。
原始日志保存在本地归档。公开摘要省略地址、会话标识和运行目录。

## 重排后本地门禁

Fork release 全量 2,356 项通过，按命令排除 38 个 external 测试。
`fault_exhausted_slave_buffers_hold_the_host_back` 通过。
原生与 WASM Clippy、隐私扫描和 diff 检查通过。
平台 Python 共 2,699 项，11 项跳过，其余通过。
Node 22 的 38 项契约、四项生成校验、diff 与 PR 范围检查均通过。

Fork #70 的 merge commit 为 `39fa30b1006f0455b6196576f309661dddc67677`。
双亲分别是基线 `08dfde83` 与已测试的候选 `14db11cb`，合并树和
候选树相同。已从远端回读里程碑标签
[`m5-milestone-c6-rfpll-cal-20261211`](https://github.com/m5agent/esp32sim/tree/m5-milestone-c6-rfpll-cal-20261211)。
平台 `ref` 和 `commit` 都钉在该 merge commit。重新钉住后的
67 项原生 Device Service 契约、四项校验、diff 和 PR 范围检查通过。
重新检出的合并源通过服务控制补丁的 `git apply --check`。

重排后 NanoC6 coex 的同一 Device Service ZIP 也逐项复算了映射。
源 4 写入 0、13，源 7 写入 0、12，源 5/6/9/10 各只写入 0。
该读回与校准、ICMP 和 ATT 证据使用同一个 ZIP 摘要。

## 平台合并

平台 merge commit 为 `d9e17efa3566e175698b519e381a00a9f0b58c2b`，双亲为 `2ad258b0` 和 `418bec95`。合并树与 CI 通过的最终平台提交一致，合并树中的 runtime lock 已回读。生产部署为 `NOT RUN`。
[network-namespace-policy 49s](https://github.com/m5agent/m5stack-esp-emulator/actions/runs/48790152630/job/150000765064) · [network-namespace-policy 48s](https://github.com/m5agent/m5stack-esp-emulator/actions/runs/48790162473/job/150000796033) · [platform-contracts 4m56s](https://github.com/m5agent/m5stack-esp-emulator/actions/runs/48790152630/job/150000764481) · [platform-contracts 4m51s](https://github.com/m5agent/m5stack-esp-emulator/actions/runs/48790162473/job/150000796629)
