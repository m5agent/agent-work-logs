# Tab5 ISP 独立复核报告

## 结论

原版 Camera 的启动、采集与预览通过 virtual-device validation。统计寄存器仍有两处可重现的协议偏差，`TAB5-01-ISP` 合并门禁未通过。运行时 PR #69 与平台 PR #469 保持开放。

复核面向产品驱动的寄存器契约，以官方 ESP32-P4 rev 1.3 TRM 第 34 章、ESP-IDF v5.5.5 和 esp_video 2.0.1 的原始驱动为依据。

Gamma 曲线按 RGB 分通道写入，更新位在启流前自清。中断源 100 和已建模完成位的屏蔽、清除，以及 RAW8 旁路均与所核对的接口一致。启用 ISP 时，实际 RGB565 走 ISP Tail、CSI Bridge FIFO 与 DW-GDMA，写入来宾缓冲区。

## 评审发现

- AF 取样级和夹具窗口不符合 ESP32-P4 rev 1.3 TRM。ISP §34.5.2.11 的 AF 读取锐化输出，锐化位于 gamma 与 RGB2YUV 之后。实现 `isp_stats.rs:200–203,218–223` 使用 gamma 前的亮度及横向差分。夹具明确设置半幅 gamma，其 Python 参考 `pattern.py:56–57` 也读取 gamma 前亮度。因此比对通过只确认该近似实现。夹具的 AF A 窗口为 1600×1200，而 §34.7.10 给出 1024×1024 上限。修复需要更换取样级，重新设计有效窗口和独立参考，并重跑来宾验证。
- AWB 的触发缺少重新武装。§34.7.11 和 ESP-IDF v5.5.5 AWB ISR 使用 `AWB_EN` 由 0 转 1 启动下次统计。实现 `isp_stats.rs:54–60` 在位持续为 1 时每帧更新结果并再次设置完成标志。现有 `isp.rs:301–307` 测试清 IRQ 后无重新触发仍预期收到 AWB 完成。该断言在独立 Rust 定向复跑中通过，确认了重复置位。正常 esp_video 连续 ISR 自己切换使能位，故固定图案元数据可以通过。
- RGB565 参考由输入 PPM 的颜色、半幅 gamma 与 RGB565 打包独立合成。原版 Camera 的参考由灰度输入旋转再镜像独立生成，再核对实际四块亮度顺序。裁剪的 SHA-256 来自观察到的帧，用于固定证据身份。

参考资料：[ESP32-P4 rev 1.3 TRM §34](https://documentation.espressif.com/esp32-p4-chip-revision-v1.3_technical_reference_manual_en.pdf#page=1561)，[ESP-IDF v5.5.5 AWB ISR](https://github.com/espressif/esp-idf/blob/b774170ff46c393eeb5e495ea37936038d3f4f4f/components/esp_driver_isp/src/isp_awb.c#L318-L322)，[ESP-IDF v5.5.5 gamma LL](https://github.com/espressif/esp-idf/blob/b774170ff46c393eeb5e495ea37936038d3f4f4f/components/hal/esp32p4/include/hal/isp_ll.h#L2404-L2445)。

## 实际复跑

- 运行时源码 `3f84855b0156b0f8b12d542885b71952d1b313fd` 和平台源码 `a8f09fa8c7ed56590eadb6d33ee31f99404bf2ea`。平台服务补丁通过 lock 所载 SHA-256 核对。Rust 1.100.1 编译的 P4 二进制为 `0ff44d92f08fe2dbd2d93bd92f21075ec42a6d346700cd87ab57233c4275f58f`。
- 固件 `b45d5a7ae8f8131357894eb883eec8abfb72208a633946b6e5acec790297cc22` 的两组 PPM 各经 CSI FIFO 与 DW-GDMA 写入三个 3,840,000 字节缓冲区。来宾计算的 CRC32 `b54da758`、`31ca0836` 和整帧 SHA-256 均吻合。AE 中央块为 117、138。AWB 计数都为 691200，累积 RGB 随图案改变。直方图 Y 模式与独立分块参考吻合。AF 返回 `141600,226560000` 与 `129600,264960000`。若仅将当前近似公式移到半幅 gamma 之后，分别得到 `70800,112800000` 与 `64800,131520000`。这说明当前数值绑定了 gamma 前的取样点，后两组数字用于辨别取样级。
- 原版 M5TabOS 0.9.2 P4v1 固件 `f880f4cfa22242ce5e9dcce486666c4fd458b751ad94d071151dbb32c432b99b` 接受首次开机与 Camera 触摸输入。SC2356 收到 `0x0100=1`，同一会话完成 126 帧 CSI DMA，并输出 `camera no ar (1600x1200, rotacao 3)`。独立旋转镜像的四块灰度顺序为 `36,92,156,220`，每块抽检 37152 个像素，观测均值为 `73,138,190,244`。实际裁剪 SHA-256 为 `0cc5dbd098dea3dd92b4ab8649754fd0ebd19c2e9716bf1c9eba17bd54f303e4`。
- CSI RAW8 两张图案通过，来宾 CRC32 为 `6ef5091c`、`7c9f530f`。UIFlow2 2.5.5 默认会话报告 `cloud_egress=granted`，面板扫描数由 6 增至 308。Tab5 Hosted BLE 选择官方 C6 2.12.6 镜像，同一连接内两次读到 `00`，虚拟时间间隔为 60.270 秒。
- 全部七个会话在停止前取得并校验 ZIP 成员 SHA-256，停止后确认租约和可变 Flash 释放。首轮 gamma 卡点保留在原记录中。同一 `b45d5a7a…` 夹具在 `8ddc8860…` 的最后串口标记是进入 `esp_isp_gamma_configure`，未见 DMA 完成。

## 覆盖边界

候选分支的目录和台账可以记录 RAW8 旁路与原版 RGB565 预览的通过证据。统计引擎的准确性仍有开放项，固定图案的结果覆盖当前代理公式。当前来宾夹具使用直方图 Y 模式。RGB 模式代码取 gamma 后的 RGB，而 TRM 指向 Demosaic，U/V 模式走同一个 Y 值回退。AE 亮度监测、AF 场景监测和 AWB 的 CCM 后采样也没有相应模型证据。保留 CCM、完整锐化滤波、其它格式和物理相机边界。

## 门禁

Rust release 工作区通过 2348 项，过滤 38 项。ISP 定向 3 项及原生/WASM Clippy 通过。平台 Python 2697 项中 2686 项通过、11 项跳过，Node 22 的 38 个脚本、四个校验器、diff、PR scope 与 GitHub 四个 CI 作业均通过。

## 复现

参见 [ISP 固件及原版 Camera](https://github.com/m5agent/m5stack-esp-emulator/tree/a8f09fa8c7ed56590eadb6d33ee31f99404bf2ea/tests/firmware/tab5_isp)、[RAW8](https://github.com/m5agent/m5stack-esp-emulator/tree/a8f09fa8c7ed56590eadb6d33ee31f99404bf2ea/tests/firmware/tab5_csi)、[Hosted BLE](https://github.com/m5agent/m5stack-esp-emulator/tree/a8f09fa8c7ed56590eadb6d33ee31f99404bf2ea/tests/firmware/tab5_hosted_ble) 与 [上一轮 UIFlow2 默认回归说明](../../../2026-12-11-tab5-accuracy/README.md)。运行时携带平台 lock 对应的 Device Service 补丁，来宾通过独立原生服务启动。

```sh
CARGO_BUILD_JOBS=4 cargo build --locked --release -p esp32sim --bin esp32sim --bin esp32sim-p4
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
gh pr checks 469 -R m5agent/m5stack-esp-emulator
```

实体设备、浏览器 Camera 来宾、JPEG、长时采集和独立性能对照为 NOT RUN。生产服务未部署。
