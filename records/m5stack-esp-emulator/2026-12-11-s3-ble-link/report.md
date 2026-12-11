# ESP32-S3 RWBLE 实现与验收

12 月 11 日先用先前固定的运行时重放。普通会话启动 AirMouseS3，原生 BLE 会话返回 409。
S3 看门狗和 BLE 低功耗路径已有部分 RWIP 寄存器行为，完整控制器执行缺少事件
调度、TX/RX 描述符和数据链路。S3 的另一个虚拟 VHCI 模式要求应用 ELF。

S3 rev0 ROM 和 ESP-IDF v5.5.4 的控制器库显示，RWBLE 位于 `0x60031000`，
交换内存映射和主要描述符布局与 C3 对应。S3 使用其地址和时钟、直接或 FIFO
中断、软件中断触发及交换内存 AES ECB。模型经源 8 交付事件，由来宾 ROM 和
应用里的控制器库处理，两个验收固件均运行 NimBLE 主机栈。C6 保留独立 BLE MAC。
[ESP32-S3 TRM](https://documentation.espressif.com/esp32-s3_technical_reference_manual_en.pdf) ·
[ESP-IDF v5.5.4 S3/C3 控制器入口](https://github.com/espressif/esp-idf/blob/v5.5.4/components/bt/controller/esp32c3/bt.c)

Device Service 的 CoreS3 和 StickS3 可显式申请 `ble`。中心通过
`subscribe-hid` 查询 HID 主服务和可通知 Report 特征，并写入来宾声明的 CCCD。
按钮输入经板型引脚交给原固件，报告通过 ATT 通知出现在同一链路。

## 重放

从平台 PR 的提交取 `tests/firmware/s3_ble_link/README.md` 及其脚本。按平台锁文件
和随附 SHA-256 准备 esp32sim、ROM、CoreS3 例程与 StickS3 原版分别运行。
`run_service.py --mode nimble` 检查原始 ATT 读回和两条来宾串口标记，
`--mode stock` 检查订阅、按键前报告计数及其后的两条 ATT PDU。回归复用
`tests/firmware/nanoc6_ble_link/run_service.py` 的 `test-bond`、`mismatch`，
以及 `tests/firmware/c6_coex/run_service.py` 的 `coex`、`no-ble`、`no-wifi`。
各执行身份和结果绑定在 [run.json](run.json)。

fork 验证使用 Rust stable、`CARGO_BUILD_JOBS=4` 与固定 ROM。Shell 复跑命令如下。

```sh
cargo test -p esp-soc --lib ble:: -- --include-ignored
cargo clippy --workspace --all-targets -- -D warnings
cargo clippy --release --target wasm32-unknown-unknown -p esp32sim-wasm --features jit-tests -- -D warnings
cargo test --release --workspace -- --include-ignored --skip external_
ESP32SIM_VQ_NATIVE=1 cargo test --release -p esp32s3 --test machine --test virtual_stops
tools/wasm-build.sh
node tools/check-wasm-sections.mjs web/wasm/esp32sim.wasm
node wasm/tests/ble-api.mjs web/wasm/esp32sim.wasm web/wasm/fw/public "$ESP32SIM_ROM_DIR/esp32c3_rev3_rom.elf"
node wasm/tests/ble-connection.mjs web/wasm/esp32sim.wasm web/wasm/fw/public "$ESP32SIM_ROM_DIR/esp32c3_rev3_rom.elf"
node tools/check-evidence-privacy.mjs
git diff --check
```

平台使用 Python 3.12 和 Node 22。OpenAPI 更新后，首轮全测发现审计清单
仍绑定旧哈希。更新清单的 S3 BLE 审计计划和哈希后复跑全套。

```sh
PYTHONPATH=platform/tools python3 -m unittest discover -s platform/tests -p 'test_*.py'
npm run --prefix platform/tests test:contracts
python3 platform/tools/runtime_coverage.py --check
python3 platform/tools/peripheral_catalog.py --check
python3 platform/tools/qemu_profiles.py --check
python3 platform/tools/project_snapshot.py --check
python3 platform/tools/check_pr_scope.py --base origin/main --head HEAD
git diff --check
```

## 协议证据

- CoreS3 以 ATT `0a1000` 读取，来宾返回
  `0b48656c6c6f20576f726c642073617973204e65696c`。串口记录
  `server: connect status=0` 和 `server: disconnected reason=531`。
- AirMouseS3 的 HID 发现返回 `0713001f00`，中心写 `121e000100` 后
  来宾回复 `13`。BtnA 两条原始 ATT PDU 为 `1b1d0001000000`、
  `1b1d0000000000`。
- 首次 CoreS3 已收到预期 ATT 值，脚本误要求仅 C6 构建会打印的
  `server: characteristic read`，验收状态为 FAIL。复跑保留同一来宾镜像，
  以原始 ATT 和实际来宾标记判定。

完整证据用运行时、ROM、镜像、帧及 ZIP SHA-256 绑定。公开结果去除广播地址
及相关广告 PDU。两条会话均先请求 ZIP，再停止并保留状态。

回滚使用 PR 的基线提交和对应运行时锁。新增功能仅在显式 `ble` 会话开启，普通
会话保留原低功耗寄存器路径，已有带应用 ELF 的 VHCI 模式仍可单独使用。

## 范围

RUNTIME-10 的原版 HID 按键子项已验收。其它 BLE 构建、配对、加密 ATT、IMU，
以及 PM1、USB CDC、受保护 Wi-Fi 和高吞吐捕获仍分别开放。浏览器 BLE、
物理 RF 和真机均为 NOT RUN。
