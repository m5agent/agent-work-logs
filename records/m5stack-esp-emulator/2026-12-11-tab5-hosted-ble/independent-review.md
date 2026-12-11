# Tab5 ESP-Hosted BLE 独立复核

复核 [运行时 PR #66](https://github.com/m5agent/esp32sim/pull/66)
与 [平台 PR #466](https://github.com/m5agent/m5stack-esp-emulator/pull/466)。
设备行为使用独立原生 Device Service，属于 virtual-device validation。

## C6 RTC 与镜像选择

- ESP-IDF v5.5.5 的 C6 控制器库 `hal_timer.c.o` 在
  `r_hal_timer_init` 访问 `0x600ae000`，在 `r_hal_rtc_intr_init`
  以中断源 7 注册处理函数。IDF 的 C6 中断表将该源命名为
  `ETS_LP_TIMER_INTR_SOURCE`。同版本控制器的主晶振路径将时钟分频到 100 kHz。
  [中断表](https://github.com/espressif/esp-idf/blob/b774170ff46c393eeb5e495ea37936038d3f4f4f/components/soc/esp32c6/include/soc/interrupts.h#L25)
  · [控制器时钟配置](https://github.com/espressif/esp-idf/blob/b774170ff46c393eeb5e495ea37936038d3f4f4f/components/bt/controller/esp32c6/bt.c#L650)
- 明确选择 `ble: {}` 或 `sidecar_version: "2.12.6"` 会加载固定的本地重建镜像，
  会话和证据 ZIP 的运行时身份同时记录 `image_origin=esp-hosted-rebuild`、
  `ble_modem_sleep=false` 和 Flash SHA-256。选择 1.4.1 使用 M5Stack 官方镜像并记录
  `image_origin=m5stack-official`。省略 `ble` 使用 Wi-Fi 的 2.0.13 从机。
- 在固定 ESP-IDF `b774170ff46c393eeb5e495ea37936038d3f4f4f` 和
  Espressif RISC-V GCC `esp-14.2.0_20260121` 下运行
  `bash scripts/build-tab5-c6-ble.sh OUTPUT`。重建的 1,288,944 字节镜像与
  原记录逐字节一致，SHA-256 为
  `6a87275ca3833a78f90339df8f052f24a50553f9e20fd5790ef13ed0c3b8149b`。
- 兼容镜像只用于显式开启 BLE 的会话。缺口登记区分最早的 BLE RTC 同步看门狗和
  后续 C6 接收窗提前。修复判据要求原版镜像跨连续连接事件保持收窗对齐并完成 GATT 读。
  现有证据把排查范围限定到 BLE 睡眠时钟、LP 定时器、RTC/MAC 时间同步和唤醒时刻。
- ESP-Hosted 2.12.6 组件为 Apache-2.0。官方 1.4.1 从 M5Stack 固定提交取得，
  所含 Espressif 库保留各自条款。两份 PR 的新增文件均为源码、文档或摘要。
  Tab5 的 ESP-Hosted 目录状态保持 `partial`，并挂接同板实测用例。

## 历史检查结果

- 首轮 Rust 全量在 S31 用例读取 ELF 时失败。原部署 ROM 集缺少 S31；
  复查使用 fork 脚本按 SHA-256 固定的官方完整 ROM 集。
- 第一次附加 sidecar 来源字段后，Python 全量发现 OpenAPI 哈希与 API audit
  清单失配。按已核对的 OpenAPI 内容重算哈希，端点集合核验和 84 项定向检查通过。

## 独立来宾结果

同一 P4 测试固件在两个从机镜像下分别运行。官方 2.12.6 对照采到 67 次接收窗
错过，最初五个收窗起点间隔为 29,653–29,658 µs，虚拟中央设备的连接间隔为
30,000 µs。官方镜像在 12 秒来宾观察窗内未读回 GATT。重建镜像在
同一虚拟中央设备和 GATT 读输入下返回 `00`，独立 Device Service 会话也记录 P4
来宾连接成功和特征读取回调。将官方 2.12.6 镜像放进重建镜像资产路径，服务返回
`503 backend_not_ready`。恢复固定摘要后能力查询重新显示可用。

- 98TAB5 1.3.0 使用官方 1.4.1，HCI Reset 与 LE Scan Enable 应答均为 0。
  HID 键鼠配对与输入为 NOT RUN，整体为 PARTIAL。
- Tab5 UIFlow2 v2.5.5 默认 Wi-Fi 使用 2.0.13，从关联到 MQTT 探针结束，
  云权限均为 `granted`。来宾串口有 `TAB5_WIFI True` 和 CONNACK `20020005`。
  CONNACK 结果为拒绝匿名登录，证明到达 MQTT 服务端。
- NanoC6 固定 LTK 通过加密 ATT 读取，错误 LTK 对照认证失败且无 ATT 数据。
  同一 NanoC6 共存用例在 Wi-Fi 已关联、DHCP 已完成、ICMP 往返 4/4 时，
  观察到 BLE 连接及 ATT 读；时序检查确认两路业务交叠。
- 每轮在停止前提取会话 ZIP，核对固件、运行时及从机身份，最终为 0 个活动租约。
  运行时、镜像、证据 ZIP 和对照记录哈希见
  [脱敏摘要](evidence/independent-review-summary.json)。

复验使用 [Tab5 探针与原版用例](https://github.com/m5agent/m5stack-esp-emulator/blob/554083263570685a65b03fa9557877127442205f/tests/firmware/tab5_hosted_ble/README.md)、
[NanoC6 加密用例](https://github.com/m5agent/m5stack-esp-emulator/blob/554083263570685a65b03fa9557877127442205f/tests/firmware/nanoc6_ble_link/README.md)、
[NanoC6 共存用例](https://github.com/m5agent/m5stack-esp-emulator/blob/554083263570685a65b03fa9557877127442205f/tests/firmware/c6_coex/README.md)。
官方 2.12.6 对照在相同 P4 运行时上以原生 CLI 运行，使用 `--ble full --ble-observe --ble-scan`，
在 6.0 秒提交连接，6.2 秒按同一 UUID 请求读取，运行到来宾时间 12 秒。

关闭 BLE 时，S3、C3、C6 Hello 固件各以同一镜像交替运行两份二进制各三次，
虚拟 30 秒内指令数逐一相等。基线和候选的中位 CPU 用户时间分别为
S3 0.34/0.33 秒、C3 3.41/3.39 秒、C6 1.92/1.93 秒。

## 自动检查

- Rust stable 1.100.1，`cargo test --release --workspace -- --include-ignored --skip external_`
  通过 2,342 项。工作区所有目标与 wasm32 的 `jit-tests` Clippy 均以 `-D warnings` 通过。
- Python 3.12，`PYTHONPATH=platform/tools python3 -m unittest discover -s platform/tests -p 'test_*.py'`
  执行 2,697 项，跳过 11 项，无失败。Node 22 的 38 项合同通过。
- `runtime_coverage.py`、`peripheral_catalog.py`、`qemu_profiles.py`、
  `project_snapshot.py` 的 `--check`、`git diff --check` 和 `check_pr_scope.py` 通过。

## 合并与边界

- 运行时合并提交 `93a1dac1066ae2081e9b3a5e3aa62d341d02ffa0`，版本标记
  `m5-milestone-tab5-hosted-ble-20261211` 已远端回读。合并树与受测 PR head
  `dce1af8609f2f9fd0101363146d7c5ab014a4dee` 完全一致。
- 平台 head `c0161995bc8fdcb80fe09b8c9be0864c2ecad9b7` 锁定上述合并 SHA，
  远端 `platform-contracts` 和 `network-namespace-policy` 均通过后合并为
  `061d24352d6eb7b3e7aef933df8181db15a8dd7a`。两组均按合并提交签入。
- NOT RUN 包括 BLE HID 键鼠配对及输入、M5TabOS 和 UIFlow2 的 BLE 应用功能、
  浏览器 Hosted BLE、Bluetooth Classic、实体硬件及现场部署。

## 从运行时合并提交重新构建

独立 Device Service 从合并提交 `93a1dac1066ae2081e9b3a5e3aa62d341d02ffa0` 构建后再次运行六个会话，各用例判定和镜像选取均复现。P4 运行时 SHA-256 为
`0757a3dfb29044d27b2532dda4bd60442d7b7dabbca7777477e0de6fbe5e5b9f`，C6 为
`297438fa2d3c630b3da5da2af0ba00118b09af546ab808a99239ef66cb8578b8`。官方 2.12.6 CLI 对照出现 67 次接收窗错过，重建镜像读回 `00`。所有会话 ZIP 回读一致，最终为 0 个活动租约。
[合并提交复验证据](evidence/merged-runtime-review-summary.json)
