# ESP Emulator 未知固件网络隔离报告

## 1. 背景

`generic-observe` 用于运行来源、启动协议或业务行为未知的兼容固件。此前
Device Service 会沿用默认的 `user` 网络后端，固件在观察窗口内可以直接
访问工作站可达网络。固件审查需要保留运行和串口观察能力，同时默认阻断
未知固件的出站访问。

## 2. 结论

实现采用最小默认值修正：

- `generic-observe` 默认选择 `net_mode=user,restrict=yes`；
- 已验证的 HTTP、smoke、DNS/UDP、BLE/GATT 测试 profile 默认保持
  `net_mode=user`；
- API 只允许 `user` 与 `user,restrict=yes` 两个值；
- `NetworkDeviceSession` 将验证后的值作为 `--net-mode` 传给
  `network_lane.py`；
- runner 的 `evidence.json` 记录实际 `network.network_backend`；
- OpenAPI、API 文档和网络 lane 文档同步说明默认值与边界。

显式选择 `user` 仍可用于受信任测试和独立 VM，但 user-mode 不是恶意软件
沙箱。该选择不会阻止不受信任代码攻击模拟器进程或消耗宿主资源。

## 3. 执行

平台回归：

```text
PYTHONPATH=platform/tools python3 -m unittest discover \
  -s platform/tests -p 'test_*.py'
Ran 101 tests
OK
```

契约检查：

```text
python3 platform/tools/runtime_coverage.py --check
RUNTIME_COVERAGE_OK

python3 platform/tools/peripheral_catalog.py --check
PERIPHERAL_CATALOG_OK
```

真实服务观察：

- 设备：StopWatch，ESP32-S3
- 固件：MotoNav v7.12.3，16,777,216 bytes
- profile：`generic-observe`
- 观察窗口：20 seconds
- session：
  `0374615c9abe469bad0f0b388c7d1a66`
- 结果：`PARTIAL`
- 串口：2,763 bytes
- serial SHA-256：
  `38844045dc58e5087446aa65c91a8887dc40b62444a7575d5eecc2514a024236`
- `network_backend`：`user,restrict=yes`
- 固件与 emulator artifact hash 均写入运行证据

## 4. 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | PASS | Python 模块、101 项平台测试和 OpenAPI YAML 解析通过 |
| transport | PASS | `generic-observe` 实际启动 esp-emu，捕获串口并完成观察窗口 |
| device_response | PARTIAL | 固件进程运行，但未声明应用级 PASS |
| data_behavior | PASS | 单测及运行证据均确认 restricted backend 被实际传递和使用 |
| visual_or_physical | NOT RUN | 本 lane 不采集屏幕，也不代表真机行为 |

## 5. 未覆盖项与风险

- 未在真机验证受限后端，因为这是仿真网络安全边界，不是硬件行为修复。
- `user,restrict=yes` 只限制 guest 网络出口；它不是恶意软件沙箱。
- 需要真正多租户、不可信租户隔离时，仍应在 disposable VM 或独立网络
  命名空间中运行。
- 未验证外部 DNS/TLS、公网服务或任意 BLE 手机互操作。

## 6. 回滚

回滚源码时 revert `0c970a4`。回滚没有固件、真机或外部服务状态需要恢复。
