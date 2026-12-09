# NanoC6 Zigbee 控制器与生命周期验证

esp32sim 原分支的通用寄存器存储已支持该固件的地址过滤，原版基线也能接受 leave。此次把四组 MAC multipan 地址迁入明确的控制器寄存器状态。两字 EUI-64 用于 MMIO 回读和过滤，PAN ID 和短地址遵循 ESP-IDF 的 16 位字段。回归测试通过 C6 总线写入地址、修改高字、拒绝旧地址，并检查新地址的 RX DMA 写入。固件读取 eFuse 后自行写入控制器。 [运行时改动](https://github.com/m5agent/esp32sim/commit/42923f13f4611baeee24f9780faa6a25233f536e)

Cooja 记录了原版的关联帧、协调器管理离网时的 TX 和 MAC ACK、离网后的双向 NWK command 和 MAC ACK。原版串口的 `ZDO Leave (0x3), status: ESP_OK`、协调器状态 0、设备重入公告和后续 ZDO IEEE Response 对应实际交换。双租约先保存证据 ZIP，再停止两会话和释放可变 Flash。隔离对照扫描却未加入。 [执行步骤](https://github.com/m5agent/m5stack-esp-emulator/tree/19725f932b990d6e89ab80ccacbdfdc61a85558e/tests/firmware/nanoc6_zigbee)

首次直接检查误将源 PAN 的两个字节计入 EUI-64。修正解析后复查同一捕获。首次服务检查把 USB 和 UART 的重复 Off 当成第二次命令，在重入后 Off 前保存了证据。改用来宾时间后复跑。两次初始失败均在[证据摘要](evidence/summary.json)保留。

平台合入文档基线时，首轮全量的四个文档断言失败。重排冲突页并保留原先的范围约束后，当前 head 通过 51 项定向检查和同 head CI 全量。

## 回归命令

```sh
cargo test --release -p esp32c6 ieee802154_extended_address_mmio_controls_rx_dma
cargo test --release -p esp32c6 --lib radio::tests
cargo clippy --workspace --all-targets -- -D warnings
cargo clippy --release --target wasm32-unknown-unknown -p esp32sim-wasm --features jit-tests -- -D warnings
ESP32SIM_ROM_DIR="$ROM_DIR" cargo test --release --workspace -- --include-ignored --skip external_
ESP32SIM_VQ_NATIVE=1 cargo test --release -p esp32s3 --test machine --test virtual_stops
PYTHONPATH=platform/tools python3 -m unittest discover -s platform/tests -p 'test_*.py'
python3 platform/tools/runtime_coverage.py --check
python3 platform/tools/peripheral_catalog.py --check
python3 platform/tools/qemu_profiles.py --check
python3 platform/tools/project_snapshot.py --check
git diff --check
python3 platform/tools/check_pr_scope.py --base origin/main --head HEAD
```

## 验证范围

- fork gate PASS。2,282 workspace、45 native VQ、23 radio、1 address MMIO/DMA，native/WASM Clippy 及隐私扫描。
- platform gate PASS。精确 head 的 CI 全量 2,659 项，跳过 11 项。51 项本机定向、四项 validator、diff 及 PR scope 均通过。[CI](https://github.com/m5agent/m5stack-esp-emulator/actions/runs/48271470652/job/148190131505)
- Wi-Fi/BLE 共存 `NOT RUN`。原版有共存库初始化，执行轨迹是单一 Zigbee 业务。
- 物理设备、RF、浏览器 WASM 和其他 C6 固件 `NOT RUN`。

回滚可以恢复平台 runtime pin 并撤销该模型提交。两个候选都留给独立评审。
