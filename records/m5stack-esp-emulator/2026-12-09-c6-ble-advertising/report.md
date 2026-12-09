# RUNTIME-11 最小广告发送路径

[问题 #415](https://github.com/m5agent/m5stack-esp-emulator/issues/415) 跟踪 ESP32-C6 原控制器校准、中断、广播与链路层 CCM。
旧 CLI 运行同一 NanoC6 应用时，串口报告应用请求启动广播，虚拟接收端没有收到 PDU。

新模型跟随 mask ROM 的 RFPLL 校准启停，通过定时状态读回返回校准结果。BLE MAC
从 HP SRAM 读取调度队列、信道和 TX DMA 缓冲，用原控制器写回描述符状态触发
BT MAC 中断源 4。验证模式使用 `--ble full --ble-observe`，由来宾固件完成配置。

NanoC6 源代码使用 fork 的 NimBLE advertiser 示例与 ESP-IDF v5.5.5，选择目标
`esp32c6`。两个独立构建产生完全一致的 bootloader、分区表、应用 BIN 和 ELF。
执行时通过 C6 ROM 启动三段 BIN。应用 SHA-256
`9c9b79a7d85336c05c9352d6e6f041ad08d494d73bdbfa679ce5e56ca2e45e56`，测试运行时二进制 SHA-256
`86fac09fbd124a90b35ca308b1206bab34242d79c17ef48b370d99372346ff78`，ROM SHA-256
`788e1d38724aeb8fd974fa10c4a7b089c02627d35342ce84b9e0b12b239f3551`。
[固定版本复现步骤](https://github.com/m5agent/m5stack-esp-emulator/blob/cfc06366ea84f98cdd6dde993fc415b40a54b954/tests/firmware/esp32c6_ble_advertising/README.md)

`virtual-device validation`。NanoC6 同一 guest 串口报告
`ble controller commit:[4adb29e,7f63735]` 与 `advertiser: STARTED`。
被动接收端读取 ADV_SCAN_IND，核对 access address `0x8e89bed6`、PDU 长度、AdvA 和
应用数据 `02010603030f180909657370333273696d`。信道 37 / 38 / 39 计数为 19 / 19 / 19。
原版 MeshCore 的复验单列在证据中。早期模型试跑出现的断言、重启与地址不匹配保留为 FAIL。
摘要省略设备地址，记录原始串口 SHA-256、字节数及地址匹配结果。[摘要](evidence/summary.json)

扫描请求、连接、链路层 CCM、浏览器、Device Service 和物理 RF 为 `NOT RUN`。
验证仅使用隔离 CLI 进程，退出时释放来宾。回滚方式是复原平台的 runtime pin。

## Native CPU comparison with BLE off

The existing benchmark used seven alternating pairs after one warm-up per arm and 30 modeled seconds per run. Each demo matched all guest instruction counts and serial hashes. Median child user CPU time follows.

| Demo | Fork base (s) | Candidate (s) | Change |
| --- | ---: | ---: | ---: |
| hello | 0.306047 | 0.301711 | -1.42% |
| c3-hello | 3.350779 | 3.361087 | +0.31% |
| c6-hello | 1.966638 | 2.005550 | +1.98% |

Every measured C6 pair was slower on the candidate. Aggregate host load was recorded. [Samples and hashes](evidence/hello-off-mode-summary.json)

首次平台全量 suite 有一项 FAIL，状态页达到 451 行，超过现有 450 行上限。已将 BLE 状态移入 NanoC6 设备矩阵行并重跑。

## Delivery checks

Each command completed successfully. The earlier C6-rejection CLI test was stopped and replaced with coverage for the accepted mode and unsupported options. The runtime binary replayed byte for byte after that test-only change.

- `cargo build --release --workspace`
- `cargo clippy --workspace --all-targets -- -D warnings`
- `cargo clippy --release --target wasm32-unknown-unknown -p esp32sim-wasm --features jit-tests -- -D warnings`
- `cargo test --release --workspace -- --include-ignored --skip external_ (2287 passed; 0 ignored)`
- `cargo test --release -p esp32c6 --test ble_aes (6 passed)`
- `cargo test --release -p esp32sim --test ble -- --include-ignored --skip external_ (12 passed)`
- `ESP32SIM_VQ_NATIVE=1 cargo test --release -p esp32s3 --test machine --test virtual_stops`
- `runtime_coverage.py, peripheral_catalog.py, qemu_profiles.py and project_snapshot.py with --check, plus check_pr_scope.py`

平台提交 `cfc06366ea84f98cdd6dde993fc415b40a54b954` 的文档契约复跑通过 8 项。
全量命令 `PYTHONPATH=platform/tools python3 -m unittest discover -s platform/tests -p 'test_*.py'` 在 265.014 秒内运行 2659 项，2648 项通过，11 项跳过，0 项失败。
