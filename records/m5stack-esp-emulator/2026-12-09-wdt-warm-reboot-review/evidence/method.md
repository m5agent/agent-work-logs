# 独立复现方法

- fork 基线 `99908ab011ba83f4f18d78b95440dd5b31397437`，候选 `f03d840b31041f87fb6eaa0d609447ad76e1cf6c`。平台基线 `739d85c02f89dbee3ccd302e69eeb4e394b45709`，候选 `1fbfbfc8e2a651b226a2339ccc3301b673482d78`。
- Apple arm64，Rust stable 1.100.1，四个构建 job。Rust 全量用例和固件执行经共享互斥锁串行运行。
- ESP-IDF v5.5.5 `b774170ff46c393eeb5e495ea37936038d3f4f4f`，干净 checkout 及固定 submodules，Espressif `esp-14.2.0_20260121`。本机 SDK 导出因缺少 GDB 失败后，构建直接使用同版本 GCC 和 SDK 的 Python 环境。
- 评审对照 ESP32 TRM §7.1，ESP32-S3 TRM §7.1 和 ESP32-C6 TRM §8.1，以及三个型号在 ESP-IDF v5.5.5 中的 reset reason 枚举和解码器。 [ESP32 TRM](https://documentation.espressif.com/esp32_technical_reference_manual_en.pdf#page=166) · [ESP32-S3 TRM](https://documentation.espressif.com/esp32-s3_technical_reference_manual_en.pdf#page=528) · [ESP32-C6 TRM](https://documentation.espressif.com/esp32-c6_technical_reference_manual_en.pdf#page=304) · [ESP-IDF Classic 枚举](https://github.com/espressif/esp-idf/blob/v5.5.5/components/soc/esp32/include/soc/reset_reasons.h)

## Fork 检查

```sh
cargo clippy --locked --workspace --all-targets -- -D warnings
cargo clippy --locked --release --target wasm32-unknown-unknown -p esp32sim-wasm --features jit-tests -- -D warnings
ESP32SIM_ROM_DIR="$ROM_DIR" cargo test --locked --release --workspace --no-fail-fast -- --include-ignored --skip external_
node tools/check-evidence-privacy.mjs
cargo fmt --all -- --check
```

前三项均 PASS，全量测试 2,285 项通过、37 项按 `external_` 过滤。格式检查在 base 和 head 各有 583 个受影响文件，差异块 11,002 → 11,035。源码的 `git diff --check` 通过。逐字节串口 golden 保留原有 135 个 CRLF 和 2 个行尾空格，标准 Git 检查会将更新行的原有字符报为行尾空白。

## 平台检查与 Device Service

```sh
python3 platform/tools/check_pr_scope.py --base 739d85c0 --head HEAD
python3 platform/tools/runtime_coverage.py --check
python3 platform/tools/peripheral_catalog.py --check
python3 platform/tools/qemu_profiles.py --check
python3 platform/tools/project_snapshot.py --check
```

五项均 PASS，新增证据 48,591 bytes。GitHub 的 `platform-contracts` 和 `network-namespace-policy` 在所评审 head 均通过。

```sh
tests/firmware/warm_reboot/build.sh esp32s3 "$RUN/cores3-a"
tests/firmware/warm_reboot/build.sh esp32s3 "$RUN/cores3-b"
cmp "$RUN/cores3-a/warm-reboot-esp32s3.bin" "$RUN/cores3-b/warm-reboot-esp32s3.bin"
tests/firmware/warm_reboot/build.sh esp32 "$RUN/core2"
python3 scripts/bootstrap-esp32sim-runtime.py --source "$FORK" --rom-dir "$ROM_DIR" --with-classic --with-c6 --output-dir "$RUN/runtime"
python3 tests/firmware/warm_reboot/run_service.py --service "$SERVICE_URL" --token-file "$SERVICE_TOKEN_FILE" \
  --device cores3 --image "$RUN/cores3-a/warm-reboot-esp32s3.bin" --out "$RUN/receipt-cores3"
python3 tests/firmware/warm_reboot/run_service.py --service "$SERVICE_URL" --token-file "$SERVICE_TOKEN_FILE" \
  --device core2 --image "$RUN/core2/warm-reboot-esp32.bin" --out "$RUN/receipt-core2"
```

在专用 Device Service 中使用 PR 的运行时锁、控制补丁以及 ROM。对定向探针，复制同一构建工程，将 `main/main.c` 替换为 [探针源码](../code/core2-mwdt1-cpu-reset.c)，并将 `CONFIG_ESP_INT_WDT` 设为 `n`。用 `build.sh esp32` 构建，然后走同一 Core2 原生会话的 artifact、firmware、session、UART0 和 evidence ZIP 路径。删除会话使用 `purge=0`。

固件原包、ELF、完整串口日志和设备会话 ZIP 存在私有证据归档。公开摘要保留哈希和筛选后的串口标记。

## C6 宿主 CPU 计时

```sh
cargo build --locked --release -p esp32sim --bin esp32sim-c6 --target-dir "$TARGET"
"$BINARY" --boot rom --rom "$C6_ROM" --flash-mb 4 \
  --bootloader web/wasm/fw/public/c6-hello-bootloader.bin \
  --ptable web/wasm/fw/public/c6-hello-ptable.bin \
  --app web/wasm/fw/public/c6-hello_world.bin --max-seconds "$SECONDS_LIMIT" --no-dump
```

同一台主机上，以 3 秒及 30 秒来宾窗口各做 7 轮，每轮轮换三种二进制的次序。宿主用户态 CPU 来自进程资源统计。串口 SHA-256 和 CLI 报告的指令计数在同窗口内完全相同。三个二进制的哈希随 [原始样本摘要](c6-benchmark-summary.json) 记录。第三个版本仅应用 [tick 除法对照补丁](../code/c6-tick-timing-ablation.patch)。

首次试跑复用了 Cargo 构建目录，三个二进制字节相同，计时作废。报告所据重测使用独立目标目录，启动前验证三个二进制 SHA-256 互不相同。
