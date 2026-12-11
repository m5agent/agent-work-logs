# Tab5 ISP 统计复审修订报告

## 寄存器行为

P4 rev 1.3 TRM §34.7.11 要求以 AWB_EN 的 0→1 边沿触发一次统计。
修复消耗一次启动状态，清中断不重新武装。定向 MMIO 测试用不同输入帧
核对计数器保持、重复写 1、撤销未完成的采样及 0→1 后更新。esp_video 夹具
读取两份 V4L2 元数据，验证 IDF 连续 ISR 重新触发。
[ESP32-P4 TRM 第 1578 页](https://documentation.espressif.com/esp32-p4-chip-revision-v1.3_technical_reference_manual_en.pdf#page=1578)
· [ESP-IDF v5.5.5 AWB ISR](https://github.com/espressif/esp-idf/blob/b774170ff46c393eeb5e495ea37936038d3f4f4f/components/esp_driver_isp/src/isp_awb.c#L318-L322)

TRM §34.5.2.11 将 AF 取样放在锐化之后。锐化旁路兼容路径使用 gamma 后
的亮度和 Bayer 2×2 横向差分。§34.7.10 限制每窗 1024×1024，TRM 未定义
超限结果，模型对相应窗口返回零。开启锐化时维持完成中断并保留上次 AF
寄存器值，滤波及场景监测仍待验证。
[ESP32-P4 TRM 第 1568 页](https://documentation.espressif.com/esp32-p4-chip-revision-v1.3_technical_reference_manual_en.pdf#page=1568)
· [窗口配置第 1576 页](https://documentation.espressif.com/esp32-p4-chip-revision-v1.3_technical_reference_manual_en.pdf#page=1576)
· [运行时提交](https://github.com/m5agent/esp32sim/commit/4857c1361cd48bc3a4abb4e94a3c8592b4b3172e)

## Virtual-device validation

平台执行提交为 `40b0d66443cd30df539561998220a353bdbede68`，交付提交为 `fcd9080176d6dac0db497d2bd64912348867c6c4`。
运行时提交为 `4857c1361cd48bc3a4abb4e94a3c8592b4b3172e`，P4 二进制 SHA-256 为
`d7995d3380fba4c9177325c942177c60fcc08d312e1217266ff1331e730020f9`。固件、图案、逐帧结果及 ZIP SHA-256
见[会话证据](evidence/summary.json)；该摘要省去会话私有标识、端点和原始日志。

| 用例 | 观察 |
| --- | --- |
| esp_video 2.0.1 RGB565 / ISP | 两张图案各三帧，CRC32 `b54da758` 和 `31ca0836`，整帧 SHA-256 匹配。每张图案读回两份完整元数据。 |
| M5TabOS 0.9.2 Camera | 两次 SCCB 写 `0x0100=1`，分别完成 141 和 142 帧 CSI DMA，旋转镜像预览匹配注入图案。 |
| SC2356 RAW8 旁路 | 两张图案 CRC32 `6ef5091c` 和 `7c9f530f`。 |
| UIFlow2 2.5.5 默认启动 | `cloud_egress=granted`，面板继续扫描。 |
| 官方 ESP-Hosted 2.12.6 | 同一次连接两次读到 `00`，间隔 60.300 来宾秒。 |

八个会话均在以 `purge=0` 停机前取证。已逐成员核对 ZIP 摘要，确认
停机后租约和可变 Flash 均释放。

## 复现与门禁

用 ESP-IDF v5.5.5 构建合并 16 MiB 夹具，原版固件以会话证据中的 SHA-256
核对。用平台固定补丁构建原生运行时，再启动独立 Device Service。各入口、
参数及产物哈希见[平台夹具](https://github.com/m5agent/m5stack-esp-emulator/tree/fcd9080176d6dac0db497d2bd64912348867c6c4/tests/firmware/tab5_isp)
和 [RAW8](https://github.com/m5agent/m5stack-esp-emulator/tree/fcd9080176d6dac0db497d2bd64912348867c6c4/tests/firmware/tab5_csi)、
[Hosted BLE](https://github.com/m5agent/m5stack-esp-emulator/tree/fcd9080176d6dac0db497d2bd64912348867c6c4/tests/firmware/tab5_hosted_ble)
复现说明。

```sh
CARGO_BUILD_JOBS=4 cargo test --release -p esp32p4 --lib isp::
CARGO_BUILD_JOBS=4 cargo clippy --workspace --all-targets -- -D warnings
CARGO_BUILD_JOBS=4 cargo clippy --release --target wasm32-unknown-unknown -p esp32sim-wasm --features jit-tests -- -D warnings
ESP32SIM_ROM_DIR="$ROM_DIR" CARGO_BUILD_JOBS=4 cargo test --release --workspace -- --include-ignored --skip external_
PYTHONPATH=platform/tools python3 -m unittest discover -s platform/tests -p 'test_*.py'
npm run --prefix platform/tests test:contracts
for validator in runtime_coverage peripheral_catalog qemu_profiles project_snapshot; do
    python3 "platform/tools/$validator.py" --check
done
git diff --check origin/main...HEAD
python3 platform/tools/check_pr_scope.py --base origin/main --head HEAD
```

Rust release 2355 项通过、38 项过滤。原生和 WASM Clippy 通过。
平台 Python 2688 项通过、11 项跳过。
Node 22 的 38 个契约、四个校验器、diff 与 PR scope 通过。执行调整及
前次失败见[结构化记录](run.json)与[独立复核](../2026-12-11-independent-isp-review/report.md)。

真实相机光学、浏览器 Camera 来宾、JPEG 和长时采集为 `NOT RUN`。
如需回退平台候选，恢复基线平台锁文件和原有服务版本；此次验收在独立服务执行。
