# ESP Emulator StickS3 WiFi/BLE lane 报告

## 1. 背景

目标是让固件审查不再只验证显示和外设，还能在受控环境中验证真实的
WiFi、DHCP、TCP 与 BLE 数据面。Tab5 按用户要求暂缓，首个目标选择当前
M5Burner 公开固件记录数最高的非 Tab5 模拟设备 StickS3。

## 2. 公开固件与热度

2026-10-22 通过公开 M5Burner API 查询：

| 设备 | 公开固件记录数 |
| --- | ---: |
| StickS3 | 181 |
| Core2 | 97 |
| CoreS3 | 61 |

公开 UIFlow2 StickS3 v2.5.3 当前镜像下载为 HTTP 200，大小
`8384512` bytes，SHA-256
`c45d4514e21d94a6c069185e08f05851c75b4747d354c1423decdefa625e1dd3`，
ESP 镜像结构有效。该镜像使用原生 USB CDC REPL 且不提供 ELF，因此 BLE
验证改用同版本、本地构建的 UART-REPL 镜像和匹配 ELF。

## 3. 实现

新增：

- `platform/tools/network_lane.py`
- `platform/tools/ble_probe.py`
- `platform/tests/test_network_lane.py`
- `docs/network-lane.md`

`network_lane.py` 为每次运行创建隔离临时目录、复制待测镜像、启动基于
`esp-emu` 的 user-mode 网络、收集串口与 BLE peer 证据、记录镜像/ELF/
emulator SHA-256，并输出机器可读 `evidence.json`。

`ble_probe.py` 使用独立 Bumble 控制器作为外部 BLE peer，执行：

1. 按设备名扫描广播；
2. 建立连接；
3. 发现 Nordic UART GATT service；
4. 订阅 TX characteristic；
5. 写入 RX characteristic；
6. 要求设备端 Python 回调收到相同 payload。

## 4. 执行结果

### ESP-IDF HTTP lane

- 固件：`http_throughput`，`939472` bytes，
  SHA-256 `29a28b76f726b5b2c4c3306fbd0b793d0d4bdef94450727c51a6a045844148b5`
- ELF：`9623800` bytes，
  SHA-256 `9851a67f11fdbe8fd3af44cba17d080731e6858963fbd034ee95b4ba31da9e94`
- 结果：WiFi 关联、DHCP、HTTP 请求、1 MiB 完整下载均 PASS
- 设备侧报告：约 `29.95 Mbit/s` emulated-time

### UIFlow2 BLE lane

- 固件：`8384512` bytes，
  SHA-256 `770f0b1c8efe9bcff89b89e87c55f5d25ce40537cc031dbc187f66a9f07b17dc`
- ELF：`46348308` bytes，
  SHA-256 `19d32f9d6424126016bb7c840605e897e4c1a54faa2d84a6369ae467210d09d4`
- 结果：广播、扫描、连接、GATT 发现、订阅、写入和设备端回调均 PASS

### ESP-IDF smoke

- WiFi/DHCP：PASS
- NimBLE advertising：PASS
- `RESULT_SUMMARY`：`passed=34 failed=0 target=esp32s3`

### 回归

- `PYTHONPATH=platform/tools python3 -m unittest discover -s platform/tests -p 'test_*.py'`
  ：89 tests PASS
- `runtime_coverage.py --check`：PASS
- `peripheral_catalog.py --check`：PASS

## 5. 验证等级

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | PASS | ESP-IDF 镜像、ELF、合并镜像构建成功 |
| transport | PASS | WiFi/DHCP、HTTP/TCP、BLE HCI 与 GATT 真实收发 |
| device_response | PASS | HTTP 200、完整 1 MiB；BLE 建立连接并收到设备端回调 |
| data_behavior | PASS | 规定 payload 从 Bumble 写入并在设备 Python 侧读出 |
| visual_or_physical | NOT RUN | 本 lane 不采集屏幕或真机物理行为 |

## 6. 已知问题

同一 UIFlow2 实例中先建立 BLE GATT 连接、再启动 WiFi 时，BLE 部分完整
PASS，但 WiFi 初始化在 `esp-emu 0.50.0` 中没有继续推进。当前 runner
因此把 WiFi/TCP 与 BLE 作为独立场景执行，不声称同实例并发已完成。

UIFlow2 工厂镜像启用 WebREPL 自动重连任务。网络建立后该任务会持续占用
UART 控制台，使后续 REPL 注入不稳定；ESP-IDF HTTP fixture 因而作为
WiFi/DHCP/TCP 的主验证路径。

## 7. 边界与风险

- 全部结果为模拟器证据，不是真机证据。
- 未验证真实射频、天线、RF 校准、功耗和共存性能。
- 未验证公网 DNS、外部网站、TLS、云端账号或证书。
- 未验证任意手机的 BLE 互操作。
- `--net user` 不是不可信固件的安全沙箱；仍需隔离 VM/网络命名空间。

## 8. 回滚

回滚源码时 revert `8425bb1` 即可；没有修改固件二进制、真机状态或外部服务。
