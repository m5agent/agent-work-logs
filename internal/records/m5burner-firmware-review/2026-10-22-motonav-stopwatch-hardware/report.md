# MotoNav v7.12.3 StopWatch 真机烧录报告

## 1. 结论

- 真机烧录：PASS
- 烧录内容校验：PASS
- 控制面 task：PASS
- 应用启动：FAIL
- 节点恢复：PASS

真机烧录和模拟器结论一致：MotoNav 在 StopWatch 上出现 NVS 初始化失败、assert、core dump 和 reboot 循环。

## 2. 烧录验证

- 设备：StopWatch 真机
- artifact：`fw-1b497b51b0544501`
- BIN SHA-256：`5bc809af778e654293e5de0c980884a26c147904594c0e0ea3aae1483fab2831`
- 大小：`1731008`
- flash task：`task-9519f34f5bd546c7`
- flash command：
  - size：`1731008`
  - sha256：与待审 BIN 一致
  - address：`0`
  - `rebooted=true`
  - task state：`passed`

说明：`task.state=passed` 仅表示控制面计划执行完成，不等于应用 PASS。

## 3. 真机启动结果

串口和摄像头均捕获到异常。

串口：

```text
[E][Preferences.cpp:47] begin(): nvs_open failed: NOT_FOUND
[E][Wire.cpp:131] setPins(): bus already initialized. change pins only when not.
[E][Preferences.cpp:47] begin(): nvs_open failed: NOT_FOUND
```

摄像头画面显示 assert/backtrace 文本，固件进入重启路径。该现象与模拟器里的 `E_SIM_APP_CRASH` 一致。

## 4. 结论边界

- 本次不是 BIN 哈希不匹配；
- 不是 StopWatch 设备完全不可用；
- 不是仅模拟器模型问题；
- 固件在真机首次启动时未能正常初始化 NVS，具体是固件初始化、工厂 NVS 数据还是产品启动依赖，需要固件作者进一步确认；
- 未提交 Burner 审核结论。

## 5. 节点恢复

烧录验证后，为避免留下崩溃循环：

- 使用节点原 UIFlow2 artifact `fw-3ee527ab34b24a56`
- restore task：`task-df4666539c1e488d`
- restore task：`passed`
- lease：已释放
- 节点最终：`online=true / node_state=idle / allocatable=true`

## 6. 证据

见 `evidence/`：

- MotoNav task final/commands/events
- MotoNav serial
- MotoNav camera assert/backtrace
- restore task final/commands
- restore serial
- restore camera
- structured summary
