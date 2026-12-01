# #238 逐板便携 STA 对照与复审余项

主服务和审查工作节点使用 `e4e612359989792031e8ccb9eee1cdeb6f12f1f6`，原生 esp32sim
`f0c9dc2cb9f8aeaa2744c01e1dd859ab5d2937ea`。验证包含早期原生驻留样本、
部署包同版本的独立验证实例，以及明确标明的历史正向证据。独立实例与
部署包使用同一运行时、ROM 与宿主源码。测试按单来宾逐项串行执行。
[原生发布与精确 StopWatch 结果](https://github.com/m5agent/agent-work-logs/blob/595599e95720b0cf9315e28b5b4a6e30792f2c7e/records/m5stack-esp-emulator/2026-11-30-esp32sim-review-sta/followups/2026-12-01-native-capabilities-and-managed-stopwatch/report.md)

控制固件从 `3e5d5122149da186362b557f4325e8bc2f95f9dd` 的
`tests/network/review_sta_controls` 构建，ESP-IDF v5.5.4 提交
`735507283d5b2f9fb363a1901172dbd9e847945d`。本次额外的逐板输入映射、
I2C 读取与构建参数由[可应用补丁](patches/0001-board-input-fixtures.patch)记录。

| 控制 | 对照符合 | 对照不符合 | 未运行 |
| --- | --- | --- | --- |
| good | 34 | 0 | 0 |
| bad | 34 | 0 | 0 |
| setup | 34 | 0 | 0 |
| offline | 34 | 0 | 0 |

下表列验证对照是否符合预期。错误密码的 PASS 单元格表示来宾收到
`wifi_auth_failed`、服务判定 FAIL 且未取得 DHCP。离线 PASS 表示
服务与数据面均为 `NOT_USED`。设置 PASS 要求在同一来宾输入后通过网络夹具。
正向对照检查固定 AP、DHCP、DNS 和 HTTP，原始事件与 SHA-256 见 [摘要](evidence/board-coverage.summary.json)。

| 设备 | 正向 | 错误密码 | 设置输入 | 离线 |
| --- | --- | --- | --- | --- |
| atom-echo | PASS | PASS | PASS | PASS |
| atom-echos3r | PASS | PASS | PASS | PASS |
| atom-lite | PASS | PASS | PASS | PASS |
| atom-matrix | PASS | PASS | PASS | PASS |
| atom-matrix-v11 | PASS | PASS | PASS | PASS |
| atoms3 | PASS | PASS | PASS | PASS |
| atoms3-lite | PASS | PASS | PASS | PASS |
| atoms3r | PASS | PASS | PASS | PASS |
| atoms3r-cam | PASS | PASS | PASS | PASS |
| atoms3r-m12 | PASS | PASS | PASS | PASS |
| atoms3u | PASS | PASS | PASS | PASS |
| atomu | PASS | PASS | PASS | PASS |
| basic-v27 | PASS | PASS | PASS | PASS |
| cardputer | PASS | PASS | PASS | PASS |
| cardputer-adv | PASS | PASS | PASS | PASS |
| core2 | PASS | PASS | PASS | PASS |
| cores3 | PASS | PASS | PASS | PASS |
| dial | PASS | PASS | PASS | PASS |
| m5stick | PASS | PASS | PASS | PASS |
| nanoc6 | PASS | PASS | PASS | PASS |
| nesso-n1 | PASS | PASS | PASS | PASS |
| papercolor | PASS | PASS | PASS | PASS |
| paperdiy | PASS | PASS | PASS | PASS |
| papermono | PASS | PASS | PASS | PASS |
| papers3 | PASS | PASS | PASS | PASS |
| stackchan | PASS | PASS | PASS | PASS |
| stamplc | PASS | PASS | PASS | PASS |
| stickc | PASS | PASS | PASS | PASS |
| stickc-plus | PASS | PASS | PASS | PASS |
| stickc-plus-se | PASS | PASS | PASS | PASS |
| stickc-plus2 | PASS | PASS | PASS | PASS |
| sticks3 | PASS | PASS | PASS | PASS |
| stickt2 | PASS | PASS | PASS | PASS |
| stopwatch | PASS | PASS | PASS | PASS |

34 款支持便携 STA 的设备完成四组对照。

实现了指定控制的独立抓包全流解析 121 份，未通过隔离检查 0 份。
逐项记录保留 36 份驻留观测和 85 份同发布独立观测，
包含重试，但不将重试前失败改写为 PASS。初始化 Cardputer 设置对照曾错误复用带 I2C
设置判断的 SDK 构建缓存，之后采用正确的 GPIO0 对照镜像重新复测。
Nesso N1 的首轮设置对照等待了 GPIO0，实测的 A 键输入经过 PI4IOE5V6408 的
I2C 输入寄存器。保留首轮数据并用匹配该线路的来宾对照复测。
普通联网应用只声称所记录的虚拟设备行为。

## 原 11 份保存任务

- Monster、Bruce CN、两份 CardOS 和 NucleoOS 的现有固定夹具数据面 PASS。该结论范围为测试执行记录收到的网络事务。
- 玄机OS 要求真实手机，审查明确给出 `EXTERNAL_DEPENDENCY / NOT_USED`，`passed=0`。
- 两份 SecTrustKey 的网络窗口为 `NOT_USED`，原任务还存在独立的输入覆盖限制。
- StopWatch 设置下完成保存的导航动作、完整 DHCP 和 `Got IP`。设置网络 PASS，后续应用网络协议 NOT_USED。
- META TV IR 对照已记录仅扫描而未关联，网络仍 PARTIAL。真实红外/电视对端没有可用虚拟夹具。
- FlipHack 的 STA 窗口未见活动，服务原始窗口 NOT_USED。其描述的 Wi-Fi 功能仍缺少可验证的应用入口和数据面，审查保留 `E_NETWORK_PARTIAL`。

原任务 11 份均关闭提交，未出现 `worker_namespace_unavailable` 或
`board_not_advertised`。完整抓包未观察到夹具之外的宿主或公网流量。
[逐任务原版 SHA-256 和网络数据](https://github.com/m5agent/agent-work-logs/blob/373f3b98fe78152844286649be76b5cd1880d5d9/records/m5stack-esp-emulator/2026-11-30-esp32sim-review-sta/followups/2026-12-01-reviewer-external-dependencies/report.md)
[#238](https://github.com/m5agent/m5stack-esp-emulator/issues/238) 保持开放以保留仍未完成的应用判定。
真实射频与外部对端未运行。这是 **virtual-device validation**。
