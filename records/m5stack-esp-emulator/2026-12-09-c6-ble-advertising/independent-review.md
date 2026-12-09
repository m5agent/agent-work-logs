# RUNTIME-11 独立评审与合并复验

## 实测结果

两份固件均以 C6 mask ROM 启动，在原生 CLI 的 TX 观察点采集广播。初次复验使用
esp32sim `3809a2ab396f490802ec4d58b4bb7ba3ea4cb265`，最终复验从 fork 合并提交
`ded278d7e2a1801c2f231a8798319a4672e0386f` 重新构建，运行时二进制 SHA-256
`e0ecf226f8a8721b1fe0a363c6c6565cce4f3b10e47ae639ecaf1d537c350887`。
两次复验的计数、AdvA 和 AD 内容一致。

| 来宾固件 | 信道 37 / 38 / 39 | BT MAC 单源中断 | 其他观测 |
| --- | --- | ---: | --- |
| NanoC6 ESP-IDF v5.5.5 NimBLE 示例 | 19 / 19 / 19 个 `ADV_SCAN_IND` | 57 | 串口出现 `ble controller commit:[4adb29e,7f63735]`、`advertiser: STARTED`。同信道相邻 PDU 间隔约 100.03–107.95 ms，匹配 100 ms 广播参数和来宾随机延时 |
| Unit C6L 原版 MeshCore v1.19.0 Companion BLE | 27 / 27 / 27 个 `ADV_IND` | 81 | AD 内的 UART service UUID 与发行源码一致。使用默认地址和独立的合成本地地址分别验证了 AdvA 的映射 |

每次运行 2 个虚拟秒，单次启动且无 RFPLL 校准超时。MeshCore 原有 SPIFFS 挂载和
IDLE task WDT 移除告警仍出现。MeshCore 关闭 BLE 模型的负对照记录 3 次 RFPLL 超时、
0 个 PDU 和 0 次 BT MAC 中断。

[初次复验、哈希和基准样本](evidence/independent-review-summary.json) ·
[最终锁定提交的复验](evidence/merge-pin-replay-summary.json)

## 实现核对

C6 ROM 的 `restart_cal` 写入模拟 I²C slave `0x62` 的控制位，
`wait_rfpll_cal_end` 以 20 µs 间隔读取状态。调度由来宾通过 BLE MAC 寄存器启动。
模型读取来宾 SRAM 的调度描述符和 TX 数据，写回描述符结果后经 INTMTX 交付中断。
ESP-IDF v5.5.5 给出 BT MAC 源 4 及复位位 15、16，公开 TRM 的源表对无线源只保留编号。
CLI 观察器读取模拟 TX 出口的 PDU 字节。两个来宾使用原始控制器代码和 ROM 启动，
执行时未传入应用 ELF。

[ESP32-C6 TRM v1.2](https://documentation.espressif.com/esp32-c6_technical_reference_manual_en.pdf#page=381) ·
[ESP-IDF v5.5.5 中断枚举](https://github.com/espressif/esp-idf/blob/v5.5.5/components/soc/esp32c6/include/soc/interrupts.h) ·
[MeshCore 固件发布](https://github.com/cassiofiorin/C6L-Meshcore/releases/tag/c6l-v1.19.0)

BLE 关闭时，以 fork 基线 `99908ab0` 和 PR head 各跑 7 个交替对，单次 30 虚拟秒。
三份 hello 来宾的指令数与串口哈希逐次相同。C6 用户态 CPU 中位数由 1.969745 s
增至 2.015628 s（+2.33%，7/7 对较慢）。源代码检查确认新增判断在设备调度步骤和
MMIO 路径。原生 S3 hello 为 +0.57%，C3 hello 为 −1.13%。

## 复现与检查

[锁定的 NanoC6 固件构建步骤](https://github.com/m5agent/m5stack-esp-emulator/blob/bc325ae8e4a9c78f9e3224e4445cec3705fe8408/tests/firmware/esp32c6_ble_advertising/README.md)
使用 ESP-IDF `b774170ff46c393eeb5e495ea37936038d3f4f4f` 和 RISC-V GCC
`esp-14.2.0_20260121`。独立重建的 bootloader、分区表、应用 BIN、ELF 与首轮哈希一致。
NanoC6 使用仓库的 `run_probe.py`。MeshCore 则使用发布镜像和下列命令，
对 TX 记录逐条核对 access address、PDU 长度、AdvA 和 AD 载荷。重载命令串行执行。

```sh
cargo build --release -j4 -p esp32sim --bin esp32sim
cargo clippy -j4 --workspace --all-targets -- -D warnings
cargo clippy -j4 --release --target wasm32-unknown-unknown -p esp32sim-wasm --features jit-tests -- -D warnings
ESP32SIM_ROM_DIR="$ROM_DIR" cargo test --release -j4 --workspace -- --include-ignored --skip external_
ESP32SIM_VQ_NATIVE=1 cargo test --release -j4 -p esp32s3 --test machine --test virtual_stops
"$ESP32SIM_CLI" --chip c6 --board m5stack-unit-c6l --boot rom --rom "$C6_ROM" \
  --flash-mb 16 --flash-image "$MESHCORE_IMAGE" --ble full --ble-observe \
  --max-seconds 2 --timeout 30s --no-dump
PYTHONPATH=platform/tools python3 -m unittest discover -s platform/tests -p 'test_*.py'
```

- Rust 2,287 项通过，37 项 `external_` 按 CI 规则过滤。两组 Clippy 与 45 项 S3
  原生虚拟量子测试通过。合并提交的源码树与复核过的 fork head 相同。
- 新 Rust 文件通过 rustfmt 检查。按 fork 既有的紧凑格式检查六个相关旧文件，
  基线 341 个差异块，候选 345 个。仓库对这些文件采用局部格式规则。
- 平台初次用本机默认 Node 26，4 项失败，错误为不支持 `--experimental-default-type=module`。
  用 Node 22 复跑，2,648 项通过，11 项跳过。GitHub 工作流配置使用 Node 20。
  文档合约 8 项、4 个校验器、PR 范围和 Git 空白检查均通过。
- 独立脚本首轮在 NanoC6 通过后遇到 Bash 3.2 的空数组错误。基准首轮解析也遗漏
  CLI 的单核指令计数格式。修正脚本后完成了两类复跑。公开摘要省略地址和原始日志，
  保留固件、ROM、运行时与日志的哈希及字节数。

## 交付和验证边界

- [esp32sim #51](https://github.com/m5agent/esp32sim/pull/51) 合并于
  `ded278d7e2a1801c2f231a8798319a4672e0386f`。
- [平台 #444](https://github.com/m5agent/m5stack-esp-emulator/pull/444) 的复验 head 为
  `bc325ae8e4a9c78f9e3224e4445cec3705fe8408`，平台主分支读取 `ref == commit == ded278d7…`。
  平台合并提交为 `38546587ca5afddd9f154cde9d3a2d5005ab7bf7`。GitHub 的平台合约和网络命名空间策略检查均通过。最终锁的本地平台全量复跑通过 2,648 项，跳过 11 项。
- 主动扫描、连接、链路层 CCM、浏览器 BLE、物理 RF 为 `NOT RUN`。
  Device Service BLE 为 `NOT RUN`，标准启动参数没有打开本次验证使用的 `--ble full`。
  RUNTIME-11 保持开放。
