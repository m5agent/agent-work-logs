# Cardputer ADV 公开固件：板级 lane 与 radio lane 分裂报告

## 背景

- 来源：用户要求从热门非 Tab5 设备开始推进 WiFi/BLE 移植，并以 UIFlow
  或公开固件验证；同时要求避免用寄存器状态“骗过”固件。
- 现象或需求：固定 Cardputer ADV 的公开 CSI Radar 固件在 `esp-emu`
  network lane 反复停在 `auto detect board:146`，无法说明 WiFi/BLE
  本身是否可用。
- 目标：判断 board detection、板级外设与 radio data plane 的真实缺口，
  并把可复用的 SoC I2C 控制器配置能力接入 network lane/Device Service。

## 结论

- 状态：`PARTIAL`；
- 关键判断：当前不是单个 I2C ID 缺失，而是 board lane 与 radio lane
  分属两个不完整后端；
- 改动范围：network lane 和 Device Service 新增受限的
  `--i2c-dev`/`network.i2c_devices` 透传、规范化、OpenAPI 契约和测试；
- 该能力可用于真实的 SoC I2C 控制器级 bootstrap，但不能宣称完整键盘、
  PMIC、触摸或传感器数据面。

### board `146` 根因

M5GFX 在该固件启动时先自动探测 SPI 面板。`esp-emu` 当前不提供该面板 ID，
所以 M5GFX 返回 `board_unknown`。随后 M5Unified 的 ESP32-S3 QFN56 分支探测
PowerHub：

```text
_probe_i2c_addr(45, 48, 0x50)
```

`esp-emu` 自带 I2C EEPROM 固定在 `0x50`，因此探测得到 ACK，固件把环境误判为
PowerHub board `146`。这与设备身份无关；即使添加 TCA8418 端点
`0:0x34,fill=0x00,reg=0x03=0x4A`，日志和 board `146` 仍完全不变。

正确 Cardputer ADV 的 M5 board ID 是 `24`。QEMU 当前返回旧 Cardputer
board `14`，也没有把 GPIO 8/9 的 ADV 区分条件建模完整。

## 证据

### 代码或配置

```text
platform/tools/network_lane.py
platform/tools/device_service.py
platform/tests/test_network_lane.py
platform/tests/test_device_service.py
docs/network-lane.md
docs/device-service-api.md
docs/device-service.openapi.yaml
```

新增行为：

- 仅接受 `PORT:ADDRESS` 和受限的 `width`、`fill`、`reg` 选项；
- 端口限定为 `0/1`，地址限定为合法 7-bit 地址，寄存器和值限定为一字节；
- 规范化后作为 `esp-emu --i2c-dev` 参数传入，并写入 network evidence；
- Device Service 默认仍为空，未知固件仍使用 `user,restrict=yes`。

### 执行

- 环境：macOS Apple Silicon；本地 Device Service；无真机；
- 固件：Cardputer ADV WiFi CSI Radar ADV v2.0；
- 固件 SHA256：
  `86a37d207c7a9f093db62e1218afccbf87cadc80a37085938919081fc63cf431`；
- network session：
  `6d6a0528cc0e4711897203d52d0db7f9`；
- QEMU session：
  `93101e24804c45b688bb59142c70048a`。

`esp-emu` network lane 的关键输出：

```text
auto detect board:146
[error] Keyboard: Unsupported board type: 146
```

命令已经实际包含：

```text
--i2c-dev 0:0x34,fill=0x00,reg=0x03=0x4A
```

结果仍为 `FAIL`，诊断分类 `board_detection`。这证明静态 TCA8418 身份端点
没有解决 M5Unified 的面板/PowerHub 探测链。

QEMU `m5cardputeradv` 的关键输出：

```text
auto detect board:14
```

240x135 首帧显示红黑配色扫描界面和 `No networks.` 文本。串口同时出现
core-dump size 错误和一次 RTC software reset，因此只能记板级/视觉
`PARTIAL`，不能记稳定应用 PASS。

### Follow-up：阻塞层分类

第一轮诊断只要看到 `auto detect board:` 就会优先归类为 board detection，
因此可能把“已识别板型后发生 assert”误归因到板级。修正后只在明确出现
`Unsupported board type`、其他 unsupported board signature 或
`board_unknown` 时建立板级阻塞，并把普通 `auto detect board:<id>` 作为上下文。

follow-up session `41b96226af534a06812f5cd0f75abf40` 再次复现：

```json
{
  "category": "board_detection",
  "blocking_layer": "board",
  "network_data_plane": "NOT RUN",
  "board_ids": [146]
}
```

新增回归覆盖了反例：`auto detect board:14` 后出现 Guru Meditation 时，
分类必须是 `crash_or_assert`，不能继续报 board detection。平台测试因此从
115 项增加到 116 项并全部通过。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | `PASS` | 平台测试 `115/115 PASS`；runtime/peripheral catalog 检查通过 |
| transport | `PASS` | I2C 参数实际出现在 Device Service 启动命令和 evidence |
| device_response | `FAIL` | `esp-emu` 仍得到错误 board `146` 并停止 |
| data_behavior | `PARTIAL` | QEMU 显示扫描 UI，但无 radio；`esp-emu` 有 radio 但未过 board init |
| visual_or_physical | `PARTIAL` | 有 QEMU `No networks.` 首帧；串口存在 reset |
| real hardware | `NOT RUN` | 本轮没有真机操作 |

Follow-up 结果：

| 检查 | 状态 | 依据 |
| --- | --- | --- |
| blocker classifier | `PASS` | 116/116 平台测试；明确 unsupported 才归 board |
| live reclassification | `PASS` | 新 session 返回 board `146`、blocking layer `board`、网络 `NOT RUN` |
| underlying board/radio split | `FAIL` | 仍无同实例 board + WiFi/BLE |

## 验证边界

- I2C register-file 端点只证明 SoC I2C controller 能完成受限传输，不证明
  TCA8418、ST7789、PMIC 或键盘的完整行为；
- `esp-emu 0.50.0` 是闭源运行时，当前没有可配置的“禁用内置 EEPROM”或
  SPI 面板模型参数；
- QEMU 可能继续使用旧 Cardputer board `14` 提供兼容显示路径，不能据此
  声称 Cardputer ADV board `24` 已建模；
- QEMU 没有与 `esp-emu` 等价的 S3 WiFi/BLE controller model，因此显示
  `No networks.` 是预期的缺 radio 表现，不是固件网络 bug 的证明；
- 下一步必须在同一实例中补齐 board model + radio，或在上游运行时增加真实
  SPI 面板/GPIO 与 I2C 拓扑控制；仅继续堆寄存器值不可接受。

## 风险与回滚

- 风险：调用者可添加最多 32 个静态 I2C 端点，但这只改变测试输入，不会
  提升设备能力声明；
- 无不可逆操作；
- 回滚：撤销源码提交
  `52cb100ecce323c3e513305c05ec915c151311d3` 即可移除透传能力和契约。
