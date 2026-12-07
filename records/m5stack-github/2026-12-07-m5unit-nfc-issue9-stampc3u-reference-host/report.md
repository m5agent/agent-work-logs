# M5Unit-NFC #9 第七轮复核：M5StampC3U 识别与参考主机归属

## 背景

`m5stack/M5Unit-NFC#9` 讨论 U216（ST25R3916）在 ESP32-C3 上 I²C 初始化失败。此前六轮已把
范围收敛到“作者单元在已知良好主机上的表现”。作者于 2026-12-07 新增两点：

1. 更正：部分早期测试是在 U216 未供电时做的，那些结果无效；
2. 新证据：改为 5 V + 共地后，在 ESP32-C3 SuperMini（SDA=GPIO10、SCL=GPIO6）上跑
   M5Unit-NFC `Detect`，仍报 `[259] ESP_ERR_INVALID_STATE` 与
   `Not detected ST25R3916 1E,07`；同时 `M5.begin()` 从 NVS 报 `M5StampC3U`（板 135），
   尽管 Arduino 选择是 `ESP32C3_DEV`。另附一个不调用 `M5.begin()` 的对照，失败相同。

作者问：(a) `M5StampC3U` 自动识别是否预期、是否影响 I²C；(b) support 能否在参考 Atom Lite
上测试其已供电的 U216。

## 结论

### (a) 识别预期，且不影响 I²C

- ESP32-C3 目标下 `M5Unified::_default_fallback_board()` 直接返回 `board_M5StampC3U`
  （`src/M5Unified.inl:1571`），与 Arduino 的 board 选择无关。
- M5GFX 的 C3 family detector 只要 USB Serial/JTAG 的 SOF 计数在前进就进入 confirm
  （`src/board_detect/m5/esp32c3.inl:51-61`），confirm 无条件 `assign(&desc_stampc3u)`
  （`:62-67`）。任何通过原生 USB 连接的 C3（含第三方 SuperMini）都满足，检测器没有区分手段。
- NVS 行不是“缓存决定”：M5GFX 读取 `AUTODETECT` 仅作为 hint（`src/M5GFX.cpp:935-942`），
  传入 `request.hint`（`:988`），检测仍会重跑；作者日志的 `stage=1/2 match=1` 正是重跑并
  再次命中，随后才回写（`:1034`）。
- 该板描述符为 `no_internal_i2c()` / `no_pins()`（`esp32c3.inl:16-20`）；M5Unified 的
  C3 I²C pin 表为空（`M5Unified.inl:180-181`），`_setup_pinmap()` 找不到行时复制
  `board_unknown` 行（`:197`，全 255），因此 `_setup_i2c()` 在 C3 上不打开任何总线
  （`:1586-1595`）。`_begin()` 对板 135
  唯一的 pin 动作是 GPIO9 `input_pullup`（按钮，`:1901`）；GPIO2 是它的 RGB LED 脚
  （`:269`）。两者都不是 10/6。
- 作者自己的对照（不调用 `M5.begin()`）得到相同的 `259` + `1E,07`，从实证上排除该识别为原因。

### (b) 本机不能做参考主机

本机没有 U216、Atom Lite、ESP32-C3，无法接收或运行作者硬件。线程里的 Atom Lite 参考 trace
来自维护者 GOB52（2026-12-03），因此“作者的单元 + 已知良好主机”只能由 M5Stack support 或
维护者在该配置上执行；单板不需要寄送。

### 新日志的读法（本轮新增事实）

`UnitST25R3916::begin()` 的 5 次重试中，`readICIdentity()` 每次进入都把 `type/rev` 清零
（`unit_ST25R3916.cpp:546-556`），失败返回 false 时保持 0。作者日志里只出现一条 `[259]`，
最终打印 `1E,07`：

```
[ 2772] i2cWriteReadNonStop(): i2c_master_transmit_receive failed: [259]
[ 2773] requestFrom(): i2cWriteReadNonStop returned Error 259
[ 2942] begin(): Not detected ST25R3916 1E,07
```

所以最后一次尝试的读是完成的，且返回 `0xF7`（`0xF7 >> 3 = 0x1E`，`0xF7 & 7 = 7`）。也就是说
加 5 V 后读通路是通的、字节稳定但错误，而不是此前“读方向完全失败/NACK 风暴”的形态。

补充：SDA/SCL 空闲 3.3 V 本身说明模块 3.3 V 轨是起来的——U216 的 R3/R4 是 2.2 kΩ 上拉到
VCC_3V3，若该轨为 0 会把两条线拉低。因此“模块其实没供电”不能解释这次日志。

## 撤回与影响

此前把间歇 NACK / `probe endTx=5` 归因到模块物理层（接触、边沿、供电）的结论，部分建立在
作者现在声明为“未供电”的 run 上。本轮明确撤回该归因，并要求作者说明哪些 run 未供电。
其中 WROOM-32U 那次最关键：它是此前把 ESP32-C3 从嫌疑名单里移出的依据；若它也在未供电之列，
则 C3 主机重新进入范围，而 Atom Lite 参考测试正好是区分“单元 vs C3 主机”的那一步。

## 证据与可复现性

- 源码版本：M5GFX `0.3.1`（作者日志的 `detector_runner.inl:55/67/112/115` 与 0.3.1 逐行一致，
  0.3.0 差一行）、M5Unified `0.3.1`、M5Unit-NFC `main` 的
  `src/unit/unit_ST25R3916.cpp`。
- 原理图：`m5stack-schematics-text/zh_CN/schematic/Unit NFC.md`（R3/R4 2.2 kΩ → VCC_3V3，
  R5 10 kΩ → I2C_EN，U3 5 V→3.3 V）。
- 本机 Device Service `/api/v1/devices`：45 个 profile，无 ESP32-C3；`nfc` unit 的 runtime
  profile 仅 admitted 在 `cores3`，且是确定性 ST25R3916 I2C fixture（恒 ACK、固定 `0x2A`），
  不能产生 NACK 或常量非寄存器字节。

## 未覆盖项

- 作者单元在 Atom Lite（SDA 26 / SCL 32 / 3.3.12 / 同一 sketch）上的结果 — `NOT RUN`。
- 事务期间 VCC_3V3、SDA 边沿/时序 — `NOT RUN`。
- 作者历史 run 的供电状态、两个读卡的批次/订单信息 — 未确认，已在评论中索取。
- 结论层级为 `code-level verification`，不是 hardware validation，也不是 virtual-device
  validation。
