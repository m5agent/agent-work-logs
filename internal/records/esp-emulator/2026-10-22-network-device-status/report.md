# ESP-Emulator 设备级网络状态契约报告

## 背景

- 来源：用户要求继续推进非 Tab5 热门设备的 WiFi/BLE 移植，并严格区分
  已移植、待验证、板级阻塞和不支持；
- 现象或需求：原目录只根据 `esp-emu` chip 和 profile 是否存在来返回
  `features.network=true`，会把“可以尝试”误写成“设备级已验证”；
- 目标：让 Device Service、OpenAPI、文档和设备矩阵共享同一套能力语义。

## 结论

- 状态：控制面契约 `PASS`，仿真数据面沿用此前已记录的证据；真机
  `NOT RUN`；
- 关键判断：网络后端存在不等于设备启动和板级初始化已经覆盖；
- 改动范围：新增 `network_status`，收紧 `features.network`、
  `network_enabled` 和 capacity 的判定，并记录已知板级阻塞。

状态矩阵：

| 设备 | 状态 | 说明 |
| --- | --- | --- |
| StickS3 | `validated` | 同实例 UIFlow2 WiFi+BLE 5/5 |
| NanoC6 | `validated` | 同实例 UIFlow2 WiFi+BLE 5/5，USB-Serial/JTAG console |
| Nesso N1 | `validated` | 同实例 UIFlow2 WiFi+BLE 5/5，USB-Serial/JTAG console |
| CoreS3 | `board-init-blocked` | chip 级网络夹具通过，但官方 UIFlow2 同实例启动仍有 I2C 初始化阻塞 |
| AtomS3R | `board-init-blocked` | 官方 UIFlow2 probe marker 未出现，出现 I2C 初始化错误 |
| StopWatch | `board-init-blocked` | 官方 UIFlow2 同实例板级初始化未到达 probe marker |
| 其余 S3 设备 | `unverified` | 可运行诊断 profile，但没有设备级 PASS |
| Core2 | `not-supported` | 缺少 ESP32 WiFi MAC/PHY 和 Bluetooth controller 路径 |
| Tab5 | `not-supported` | 当前任务明确暂不推进 |

## 证据

### 代码或配置

```text
platform/tools/device_service.py
tests/uiflow2/device_matrix.json
docs/device-service-api.md
docs/device-service.openapi.yaml
docs/network-lane.md
docs/project-backlog.md
platform/tests/test_device_service.py
```

关键行为：

- `features.network=true` 仅在 `network_status=validated` 且存在 profile
  时成立；
- 没有 `esp-emu` chip 的设备强制为 `not-supported`，不继承矩阵默认值；
- `board-init-blocked` 和 `unverified` 仍保留可诊断 profile，但不计为 PASS；
- 非法状态会在加载设备矩阵时直接报错。

### 执行

- 环境：macOS Apple Silicon，本地 Device Service，无真机；
- 命令：

```bash
PYTHONPATH=platform/tools python3 -m unittest discover \
  -s platform/tests -p 'test_*.py'
python3 platform/tools/runtime_coverage.py --check
python3 platform/tools/peripheral_catalog.py --check
ruby -e 'require "yaml"; YAML.load_file("docs/device-service.openapi.yaml")'
```

- 结果：平台测试 113/113 PASS；runtime coverage 与 peripheral catalog
  均 PASS；OpenAPI YAML 可解析。

服务重启后对设备目录做实际读取，返回结果与矩阵一致。抽查结果保存在
`evidence/device-catalog-summary.json`。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | `PASS` | Python 和 JSON/YAML 契约检查通过 |
| transport | `PASS` | 重启后的 Device API 返回实际 `network_status` 字段 |
| device_response | `PASS` | 已验证设备返回 `features.network=true`，阻塞/不支持设备返回 `false` |
| data_behavior | `PASS` | 字段由矩阵和 chip 能力驱动，非法状态加载失败 |
| visual_or_physical | `NOT RUN` | 本轮没有真机操作 |
| real hardware | `NOT RUN` | 仿真结果不能替代真实 WiFi/BLE 验证 |

## 验证边界

本轮没有重新执行 StickS3/C6 的完整网络 session；`validated` 沿用同仓库此前
已归档的 WiFi/DHCP 与 BLE GATT/guest receive 证据。本轮新增的是一个经过
测试的能力声明层，用来阻止把 chip/profile 的可执行性误写成设备级 PASS。

CoreS3、AtomS3R、StopWatch 的下一步不是继续注入寄存器或 fake board，而是补
真实板级 I2C/SPI/GPIO/面板和器件行为，直到官方 UIFlow2 在同一
`esp-emu` 实例进入 probe marker。Core2 需要独立补齐经典 ESP32 WiFi MAC/PHY
与 Bluetooth controller。

## 风险与回滚

- 风险：状态是人工矩阵声明，新增设备必须同时提交运行证据，否则保持
  `unverified`；
- 无不可逆操作；
- 回滚：撤销 `adfb4e0` 即可恢复旧的 chip/profile 布尔判定，但会恢复本次
  修正掉的能力误报。
