# Core2 experimental WiFi through Device Service 报告

## 背景

Core2 stock UIFlow2 已经通过独立 OpenMAC harness 完成 scan、association、
DHCP、IP 和受控 HTTP。下一步目标是把同一条真实 guest 数据路径接入
Device Service，使功能审查可以创建可观察的 session，并在同一 QEMU 实例中
读取 serial、frame、QMP/QOM 和网络证据。

第一次服务级执行停在 `flashing`，`pid=null`。该阶段仍调用旧的两阶段虚拟
烧录流程，而输入已经是 firmware store 生成的完整 16 MiB flash 镜像。

## 根因与改动

问题不在 WiFi 模型，而在 Device Service 的 provisioning 路径：

1. firmware store 已经生成完整、精确大小的 flash 镜像；
2. `prepare_flash` 仍尝试调用 esptool；
3. `qemu-wifi` 的 session 因此在安装 guest 前阻塞在 `flashing`。

修复只作用于 `runtime=qemu-wifi`：

- 要求输入字节数严格等于 Core2 flash 大小；
- 重新计算 SHA256 并与 firmware ID 比较；
- 校验 `0x0` 或 `0x1000` 处的 ESP bootloader；
- 校验 partition table、app image 和 ESP32 chip ID；
- 通过校验后直接使用该完整镜像的 session-isolated copy；
- 部分镜像返回 `complete_flash_image_required`，不静默 padding；
- 其他 `qemu`/`network` runtime 的原有校验不变。

同时新增：

- `runtime=qemu-wifi` 和 `profile=core2-openmac`；
- `M5_CORE2_WIFI_QEMU` 环境门控与可执行文件检查；
- 同一实例 `misc.esp32_wifi` NIC；
- readiness retry，仅针对启动前已知 `ready_timeout`、`session_exited` 或
  `qmp_timeout`；
- marker-based `/network` evidence；
- evidence ZIP 中的 `network/evidence.json`；
- frame/QOM/display capability 与普通 QEMU lane 对齐；
- stopped/failed session 恢复时保留 `qemu-wifi` runtime。

## 执行

### Probe rebuild

使用当前仓库探针重新构建 Core2 UIFlow2，而不是放宽旧镜像缺失的
`CORE2_HTTP_OK` marker：

```text
PYTHONPATH=.work/py python3 tests/network/core2_openmac_wifi/run_test.py
  --qemu <patched-qemu>
  --out-dir <temporary-output>
  --timeout 20
  --attempts 5
```

harness 第 1、2 次在 WiFi active 前命中已知 Core2 cache 启动 flake，第 3 次
完整 PASS。构建镜像随后上传到 Device Service。服务 session 第 1 次启动即
完整 PASS。

### Device Service

执行路径：

1. 上传 16 MiB merged image；
2. 创建 Core2 firmware record；
3. 创建 `runtime=qemu-wifi` session；
4. 等待 `CORE2_WIFI_RESULT: PASSED`；
5. 读取 `/network`、`/frame.png`、`/qom`、`/events`、`/evidence`；
6. stop 时 `purge=0`，保留历史 session。

关键 serial marker：

```text
CORE2_WIFI_ACTIVE True
CORE2_WIFI_SCAN_OK 3
CORE2_WIFI_CONNECTED True
CORE2_WIFI_IP 10.0.2.15
CORE2_HTTP_RX b'HTTP/1.0 200 OK\r\nServer: SimpleH'
CORE2_HTTP_OK
CORE2_WIFI_RESULT: PASSED
```

同一实例同时满足：

- `state=running`；
- QMP/QOM 可查询，`/machine` 为 `m5core2-machine`；
- framebuffer 可抓取为 `320x240` PNG；
- evidence ZIP 含 serial、frame、QOM 和 network evidence；
- stop 后 `network.status=PASS`，serial/frame 仍可读取。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | `PASS` | 当前 Core2 UIFlow2 probe 重建成功；完整回归 124/124 |
| flash | `PASS` | 完整镜像 SHA、bootloader、分区和 chip 校验后直载；非真机烧录 |
| transport | `PASS` | stock guest 发出 802.11 请求并收到 QEMU AP 响应 |
| device_response | `PASS` | `network.WLAN.scan()` 返回 3 个 AP |
| data_behavior | `PASS` | association、DHCP、IP、TCP/HTTP 200 同实例完成 |
| visual_or_physical | `PARTIAL` | framebuffer 抓取 PASS；probe 未绘制 UI，画面正确性 NOT RUN |
| real hardware | `NOT RUN` | 没有真机射频或烧录验证 |

## 验证边界

- WiFi 模型使用固定的 QEMU user-net 和测试 AP，不是真实 RF、完整 PHY、
  安全握手或流量隔离；
- DNS、公网访问、重连、WPA/WPA3 和长稳性没有执行；
- BLE 未实现，OpenMAC WiFi patch 不包含 classic ESP32 BT controller；
- Core2 启动仍有已知间歇 cache panic，因此服务支持有限次数重试；
- 当前 patched QEMU 不在默认 checkout 中，由环境变量显式选择；
- 本轮没有把 Core2 标为普通 `validated`，catalog 的
  `features.network` 仍为 `false`；
- 所有结论都是 simulation-only，不是实机 PASS。

## 风险与回滚

- 回滚源码使用 `git revert ade9096280d4c0a07c12974aa630533d69696aa1`；
- 回滚运行态可 unset `M5_CORE2_WIFI_QEMU`，服务会重新禁用该 runtime；
- QEMU patch 可在隔离 checkout 中 reverse apply；
- 无真机擦除、烧录或其他不可逆操作。
