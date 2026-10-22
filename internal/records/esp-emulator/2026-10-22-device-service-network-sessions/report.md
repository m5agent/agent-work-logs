# Device Service network/BLE session integration 报告

## 1. 目标

把已验证的独立 network lane 接入 Device Service，使固件审查任务能够：

1. 上传普通固件和可选 ELF；
2. 创建可见、可等待、可停止的 network 租约；
3. 读取串口和机器可读网络证据；
4. 下载包含日志与 artifact 哈希的证据 ZIP；
5. 将 board-peripheral 结论与 network/BLE 结论分开。

## 2. 实现

`DeviceService` 现在根据创建请求的 `runtime` 选择 QEMU 或 network session。
Network session：

- 复制完整 firmware 到会话私有目录；
- 以已验证的 `esp-emu` profile 启动 `network_lane.py`；
- 监控 runner 进程并把最终 evidence 映射到 session 状态；
- PASS 完成后进入 `stopped`，失败或 PARTIAL 进入 `failed`，
  `network.status` 保留细分结果；
- 通过 `wait_for_completion=true` 等待一次性任务结束。

设备能力按 backend 的 `esp_emu_chip` 精确返回。Core2 和 Tab5 当前为
`features.network=false`；S3/C6 设备列出可用 profile。

## 3. 实际服务执行

| 设备 | 芯片 | Profile | 结果 | 关键检查 |
| --- | --- | --- | --- | --- |
| StickS3 | ESP32-S3 | `esp-idf-http` | PASS | DHCP、HTTP 200、1 MiB complete |
| CoreS3 | ESP32-S3 | `esp-idf-http` | PASS | 同一 profile、不同设备 ID |
| NanoC6 | ESP32-C6 | `esp-idf-http` | PASS | 无 PSRAM 参数、DHCP/HTTP complete |
| Nesso N1 | ESP32-C6 | `esp-idf-http` | PASS | 同一 C6 路径 |
| StickS3 | ESP32-S3 | `uiflow2-sticks3` BLE | PASS | scan/connect/GATT/subscribe/write/callback |

CoreS3 session：`711c89d006de40808b2991a4b96e21a0`

NanoC6 session：`64ad676c5eba4d7aad7ca6fa0bf807fa`

Nesso N1 session：`2d03c330507d48a0b149993ffe223a7b`

StickS3 BLE session：`9169d7cfab3f49d0940ddb02b27c747f`

## 4. 边界

Network session 是独立 lane，不提供 board framebuffer、input、QOM 或同实例
外设状态。UIFlow2 同一实例中 BLE 与 WiFi 仍未同时完成，因此二者使用两个
独立场景，不能合并成单一 PASS。

所有结论均为模拟器证据；未执行真机射频、BLE 手机互操作、TLS、公网或云服务验证。

## 5. 回归

```text
PYTHONPATH=platform/tools python3 -m unittest discover -s platform/tests -p 'test_*.py'
Ran 95 tests
OK

runtime_coverage.py --check
RUNTIME_COVERAGE_OK

peripheral_catalog.py --check
PERIPHERAL_CATALOG_OK
```

## 6. 通用陌生固件 follow-up

提交 `4cd8c75` 增加 `generic-observe` 模式：

- 无预期 marker 时只记录串口和运行窗，状态固定为 `PARTIAL`；
- 通过 `expected_markers`/`--expect` 才形成应用级 PASS/FAIL；
- Device Service 对 `PARTIAL` 观察结果保留为 `stopped`，不误报失败或 PASS。

使用公开 MotoNav v7.12.3（1,731,008 bytes，
SHA-256 `5bc809af778e654293e5de0c980884a26c147904594c0e0ea3aae1483fab2831`）
实测 6 秒观察窗，捕获启动、I2C、触摸 chip ID 和 NVS 日志，结果正确为
`PARTIAL`，serial SHA-256
`38844045dc58e5087446aa65c91a8887dc40b62444a7575d5eecc2514a024236`。

## 7. DNS/UDP follow-up

提交 `9d82ae2` 增加 `idf-dns-udp` profile 和可重建 fixture
`tests/network/idf_dns_udp/`。S3 实测：

- WiFi association + DHCP PASS；
- `example.com` 经 host-forwarder 解析为 `198.18.0.86`；
- UDP payload `M5_DNS_UDP_PROBE` 到达 disposable host peer；
- guest 收到 `UDP_REPLY:M5_DNS_UDP_PROBE`；
- `DNS_UDP_RESULT: PASSED`。

DNS 仍是 host-forwarder 路径，不是隔离 resolver。受控端口 53 resolver
继续列为后续工作。

## 8. 同实例 WiFi+BLE follow-up

提交 `bb0c5b3` 修正了 UIFlow2 同实例测试的输入竞争。原现象不是 WiFi/BLE
无线电共存失败，而是 WebREPL 在 WiFi 启动后占用 REPL 输入，导致批量注入
的后续命令被截断。

Runner 现在按唯一定时器/状态 marker 分五个阶段注入：

1. 中断启动菜单；
2. 暂停 boot.py 并硬复位；
3. 启动 `BLEUARTServer`；
4. 准备 WLAN 并安装一次性 timer callback；
5. 在 WiFi 启动前注入最后一条 `connect()`。

Device Service session `55f7c613430545a389c32c355787a9cd` 实际 PASS：
WiFi association、DHCP、BLE scan/connect/GATT/write 与 guest callback
同时成立。

## 9. C6 WiFi/BLE coexist follow-up

提交 `202c836` 增加 `esp-idf-coex` profile。以 ESP-IDF
`bleprph_wifi_coex` 为 fixture，Bumble 可扫描 `nimble-bleprph`、连接、
发现 security-test GATT、写入 static characteristic 并读回；同时 WiFi
保持 DHCP 租约并持续产生 ICMP reply。

Device Service session `6e9d0f7bb7a34ba285d4636629893559` 的 WiFi/DHCP、
BLE scan/connect、GATT write/readback 和 WiFi-still-active 全部 PASS。

## 10. 回滚

Revert `e4b8d61` 可移除服务网络 session；revert `0458f2c` 可恢复静态固件
URL 行为；revert `4cd8c75` 可移除通用观察模式；revert `9d82ae2` 可移除
DNS/UDP profile；revert `bb0c5b3` 可恢复旧的独立 UIFlow2 场景。没有修改
真机、外部账号或远端固件。Revert `202c836` 可移除 C6 coexist profile。
