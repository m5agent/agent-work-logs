# RUNTIME-11 验证报告

## 中断源

ESP-IDF v5.5.5 C6 控制器库将 `r_ble_phy_isr` 和 DTM ISR 分配给源 4，
将 `r_hal_rtc_irq_handler` 分配给源 7。同一版 SDK 的 INTMTX 头文件
定义 5/6/9/10 的偏移。TRM v1.2 §10.3.3.3 规定写 0 禁用该路由。
[ESP32-C6 TRM](https://www.espressif.com/sites/default/files/documentation/esp32-c6_technical_reference_manual_en.pdf)
· [ESP-IDF v5.5.5 中断枚举](https://github.com/espressif/esp-idf/blob/v5.5.5/components/soc/esp32c6/include/soc/interrupts.h)

| 源 | 固定镜像观察 | 后续证据入口 |
| --- | --- | --- |
| 5 `BT_BB` | 清零。已识别的 PHY/DTM handler 使用源 4。 | 取得启用 BB TX/RX 事件的固件，追踪状态和 ISR 清除。 |
| 6 `BT_BB_NMI` | 清零。固定库未定位对应 workaround handler。 | 厂商的对应芯片修订与 NMI 测试镜像。 |
| 9 `BLE_TIMER` | 清零。库导出 compare set/status/clear，样本未访问这些地址。 | 启用 compare IRQ 的固件，观察到期和取消对照。 |
| 10 `BLE_SEC` | 清零。加密 ATT 在同一重放读到 CCM DMA 完成位，并校验 MIC。 | 启用安全单元完成 IRQ 的固件，关联 DMA 状态与 ISR。 |

Tab5 的低功耗 RTC 已在源 7 的单独寄存器窗口观察到 165 次置位状态读取，
同一 CLI 重放的 GATT 返回 `00`。四个待查源的正向触发与屏蔽对照各为
`NOT RUN`，因此保留开放。

## RFPLL 电荷泵

coex 基线从设备 `0x62` 写 `0x0F[5]` 启动后，在 `0x600AF804` 轮询
`0x0E[7]` 100 次均未完成。串口报告 `chgp_cal no done!!!`，应用仍
完成 4 个 ICMP Echo Reply 和 ATT `00`。额外一次读取取 trim。
候选按来宾写入启停校准，从启动写 `0x05200f62` 到首次读取
`0x04800e62` 闭环，模型使用一个 20 µs 的来宾轮询间隔并保留 trim 数据。

首个候选 `1f94c2b9e9b5076bc4a45240182c8ce589b6cbf3` 在 BLE-off 也启用
校准，ESP-Hosted 缓冲耗尽测试触发固定时间断言失败 `half a second late`。
最终候选沿用完整 BLE 开关。源 5/6/9/10 缺少事件来源的固件证据，未建模。

## 来宾验证和复现

固定 NanoC6 运行扫描、明文与加密 ATT 和错 LTK 对照。MeshCore 使用原版
v1.19.0 BLE companion 镜像，铺满 16 MiB Flash。共存夹具分别用 coex、
no-ble 和 no-wifi，Tab5 原版 2.12.6 从机重新验证同一连接 60 秒后读取。
使用项目内 `tests/firmware/{nanoc6_ble_link,c6_coex,tab5_hosted_ble}/run_service.py`
启动并采集。保留的摘要包含固件、来宾 Flash、ROM、运行时、租约和 ZIP
哈希。每个租约在导出证据后用 `purge=0` 释放。

CLI 重放对同一固定样本增加 `--debug mmio`，筛选
`0x60010014/18/24/28` 的写入，以及 `0x600AF804`、`0x600A94C0` 和
`0x600AE010/14/34` 的相关访问。源码、原版镜像来源、完整运行参数及
证据边界见平台 PR 的证据页。

## 回滚

平台重新指向本轮 fork 修改前的固定提交，可恢复此前的 RFPLL 行为。
源 5/6/9/10 的验收继续按缺口登记的逐源条件执行。

## BLE-off 配对基准

基线 fork `0a4a25b7161719c38fbcd5bd8e289bd8c8b24928` 与候选均
使用 Rust 1.100.1 release 构建和同一 service-control 补丁。预热一轮后
交替运行 7 对，每次 30 个来宾秒。三组的来宾指令数、周期和串口
SHA-256 逐对一致。

| 固件 | 指令数 | 基线 → 候选中位用户 CPU 秒 |
| --- | --- | --- |
| S3 Hello | 11,934,005 + core1 9,803,092 | 0.345570 → 0.342774 |
| C3 Hello | 4,800,000,000 | 3.412518 → 3.419612 |
| C6 Hello | 4,800,000,000 | 1.923355 → 1.936498 |

C6 候选慢 5/7 对，两组范围重叠，测试时的一分钟主机负载是
5.46–6.00。该数据记录本轮实测差异，范围限于三个固定固件。
[每轮结果](evidence/summary.json)

## fork 代码门禁

使用固定 mask ROM 路径。两种 Clippy 均退出 0，release workspace
2353 项通过，按 CI 规则筛掉 38 个 `external_` 样例。
BLE-off ESP-Hosted 缓冲耗尽用例单独通过。

```sh
cargo test --locked --release -p esp32c6 --lib rfpll_
cargo test --locked --release -p esp32sim --test cosim \
  fault_exhausted_slave_buffers_hold_the_host_back -- --include-ignored
cargo clippy --locked --workspace --all-targets -- -D warnings
cargo clippy --locked --release --target wasm32-unknown-unknown \
  -p esp32sim-wasm --features jit-tests -- -D warnings
ESP32SIM_ROM_DIR="$ROM_DIR" cargo test --locked --release --workspace \
  -- --include-ignored --skip external_
node tools/check-evidence-privacy.mjs
git diff --check
```
