# CoreMatrix ESP32-C61 原生 STA 验证

## 控制器数据路径

固定 ESP-IDF v5.5.5 STA 示例、ELF、C61 Wi-Fi 库和 rev100 ROM 后，沿 `hal_init`、`hal_mac_txq_enable`、`wDev_ProcessFiq` 和 `hal_mac_rx_get_last_dscr` 定位实际驱动的 MMIO。C61 从 `0x600ad800` 读取微秒时基，使用 `0x600a4d6c` 起的 11 个 TX 队列。普通 RX 帧使用 64 字节元数据与长度头，DMA 描述符长度字段为 14 位。MAC 事件经 CLIC 源 0 投递并由驱动清除，modem syscon `0x600a9c10` 位 9 控制 MAC 复位。

只增加 C61 MAC 与 SoC 总线接线。复用共享 StationLink 的虚拟 AP、DHCP、DNS、SNTP 和受限出站。Device Service 只有在当前 runtime 声明 `c61-wifi-sta` 与 `net-restricted` 时才为 CoreMatrix 默认启用该路径。按全镜像或登记的官方基底校验云端准入。

## 同路径验收

- CoreMatrix v2.5.5 原镜像在默认会话启动，串口确认连接虚拟 AP。抓包包含 DHCP `DISCOVER/OFFER/REQUEST/ACK`。来宾以相同地址发出 DNS 和 UDP/123 请求，验证 `NET08_NTP 48 LOCL net08ntp`。运行时记录 TX/RX DMA 和 IRQ 清除。
- `network: null` 关闭 AP。来宾保存测试 NVS 配置后调用 `machine.reset()`，通过 C61 ROM 所用的 LP_AON CPU 复位位触发重启。计数递增且复位原因是 12，重启仍使用所保存的 SSID 并读回两个值。未获得租约，无 RX DMA 或 pcap。将会话中实际保存的 NVS 内容用于下一轮默认虚拟 AP 会话，原镜像优先使用保存值，该 SSID 缺少对端，因此没有 DHCP 租约。整镜像变化使其云端身份校验返回 `unrecognized_image`。
- CoreMatrix v2.5.4 离线复现 `SSID: Not Found` 和 `>>>`，16×16 点阵的启动画面、绘图和 Quick Start “Hi” 分别亮起 36、12、38 个像素，216 字节 USB REPL 及九组 A/B/C 输入通过。
- 固定 IDF v5.5.5 STA ELF 在 C61 WPA2 对照中取得租约。NanoC6 官方 v2.5.5 默认会话完成来宾 DHCP、DNS 和受控回包。另运行固定 ESP-IDF C6 共存镜像的共存及 Wi-Fi-only、BLE-only 对照。
- 首轮 Device Service 的 pcap 已记录 DORA。验收脚本在来宾刚收到 DHCP ACK 时发送中断，并把 UART 程序的 `running` 回执视为完成。保留首次失败。复测等待原版启动返回 REPL 并取得 DNS 和 SNTP 响应。该轮 DNS 抓包比较漏掉完全限定域名的末尾点，修正后重放并校验 SNTP 请求与回包的 payload SHA-256。第三轮默认联网验收通过，离线轮写入 NVS 后，定时回调未在观察窗口内触发复位。第四轮调用 `machine.reset()` 后来宾仍执行且 `reset_count=0`。第五轮直接写入 ROM 同一 LP_AON 位也未复位。C61 分派按 4 KiB 对齐的块地址比较未对齐的寄存器地址，复位分支不可达。改为比较完整寄存器地址后，最终轮用原来的 `machine.reset()` 记录实际复位计数、新的 ROM 启动、保存的 SSID 和来宾读回。首次上传保存的 NVS 镜像时，Device Service 按 16 MiB 补齐 Flash，验收脚本拿补齐前的 SHA 比较而失败。之后直接提交完整的 16 MiB 镜像并重放。

证据 ZIP 均在停止会话前导出。会话停止后保留历史，释放 worker 和可写 Flash。测试连接限制在模拟器内，云端配对、C61 BLE、浏览器 Wi-Fi、真机及物理 RF 为 `NOT RUN`。

## 复现

按平台 `tests/firmware/corematrix_backend_feasibility/README.md` 固定 ESP-IDF v5.5.5、RISC-V GCC 和两个 UIFlow2 原版输入。用 `scripts/bootstrap-esp32sim-runtime.py --with-c61 --with-c6 --rom-dir "$ROM_DIR"` 构建锁定版本。启动独立 Device Service，设 `M5_ESP32SIM_UIFLOW_CLOUD=0`，按设备目录缓存原版镜像。

```sh
python3 tests/firmware/corematrix_backend_feasibility/run_station_service.py \
  --base-url "$SERVICE_URL" --token-file "$TOKEN_FILE" \
  --firmware "$COREMATRIX_255" --output "$STA_EVIDENCE"
python3 tests/firmware/corematrix_backend_feasibility/run_stock_service.py \
  --runtime esp32sim --port "$STOCK_TEST_PORT" \
  --firmware "$COREMATRIX_254" --out-dir "$STOCK_EVIDENCE"
python3 tests/firmware/corematrix_backend_feasibility/run_station_service.py \
  --device nanoc6 --base-url "$SERVICE_URL" --token-file "$TOKEN_FILE" \
  --firmware "$NANOC6_255" --output "$C6_EVIDENCE"
```

共存、无 BLE 和无 Wi-Fi 三组使用同一 C6 镜像与 ELF，复现入口为 `tests/firmware/c6_coex/run_service.py --mode coex|no-ble|no-wifi`。固定输入、控制器计数、串口片段及 pcap/ZIP SHA-256 见[执行证据](evidence/native-station-summary.json)。

## 回滚

服务回滚时恢复平台上一提交及其 esp32sim lock，重新安装对应 runtime。旧 runtime 不声明 C61 STA 功能，CoreMatrix 回到原有离线路径。已上传原版镜像和用户保存的数据不需要转换。

## 平台门禁

Python 3.13.15 和 Node v22.23.5。

- `PYTHONPATH=platform/tools python3 -m unittest discover -s platform/tests -p 'test_*.py'` 运行 2,700 项，通过 2,689 项，跳过 11 项，耗时 237.287 秒。
- `python3 platform/tools/runtime_coverage.py --check`、`python3 platform/tools/peripheral_catalog.py --check`、`python3 platform/tools/qemu_profiles.py --check` 和 `python3 platform/tools/project_snapshot.py --check` 均报告 `OK`。
- `npm run --prefix platform/tests test:contracts` 通过。
- `git diff --check`、`git diff origin/main..HEAD --check` 及 `python3 platform/tools/check_pr_scope.py --base origin/main --head HEAD` 通过，scope 检查解析 1,170 份 JSON。

## fork 门禁

- `cargo test --locked --release -p esp32c61` 通过 6 项。
- `cargo clippy --locked --workspace --all-targets -- -D warnings` 和 `cargo clippy --locked --release --target wasm32-unknown-unknown -p esp32sim-wasm --features jit-tests -- -D warnings` 均通过。
- `cargo test --locked --release --workspace -- --include-ignored --skip external_` 通过 2,354 项，0 失败，按 CI 过滤 38 项。
- `ESP32SIM_VQ_NATIVE=1 cargo test --locked --release -p esp32s3 --test machine --test virtual_stops` 通过 48 项。
- `node tools/check-evidence-privacy.mjs` 和 `git diff m5/m5/main --check` 均通过。

公开摘要省略会话原 ID、虚拟 MAC、内部地址和原始串口中的本机路径。会话和原始记录保留 SHA-256，用于追溯。
