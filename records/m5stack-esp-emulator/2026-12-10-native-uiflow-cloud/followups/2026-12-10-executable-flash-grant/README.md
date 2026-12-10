# UIFlow2 云端授权绑定可执行 Flash

- 日期为 2026-12-10（UTC+08:00）。
- 结果为 `PASS`（CoreS3）与 `PARTIAL`（NanoC6 复位后来宾探针 `NOT VERIFIED`）。
- 工作类型为 `code_change`。
- 来源为 [平台 #449](https://github.com/m5agent/m5stack-esp-emulator/pull/449)、[运行时 #55](https://github.com/m5agent/esp32sim/pull/55)，接续[复审修复记录](https://github.com/m5agent/agent-work-logs/blob/ef558a15/records/m5stack-esp-emulator/2026-12-10-native-uiflow-cloud/followups/2026-12-10-egress-review-fixes/README.md)。
- 源码为平台 `b5facb3dbb41753702365dce975991c4fd3debd1`（执行时 `af896eee17775b74745a3ca7c5a45507cdfd8bac`）、运行时 `6938ce622dd31b3b09ad5410ed98ad5e2bf48078`。
- 环境为 macOS arm64、自有端口 19243 的隔离 Device Service、CoreS3 与 NanoC6 官方 UIFlow2 v2.5.5 虚拟设备。

默认云授权现在绑定会话实际安装的可执行区：启动区与分区表扇区、OTA 选择数据、全部
应用槽（含空闲槽）。来宾经模拟 SPI 控制器写入空闲 OTA 应用分区后，服务立即返回
`revoked: executable_flash_modified`，运行时复位已放行的 TCP 流，`machine.reset()`
后保持 `revoked`。只写 VFS 分区的会话跨复位保持 `granted` 并再次收到 MQTT
`20020005`。篡改镜像得到 `unrecognized_image`，`network: null` 得到 `disabled`。

NanoC6 复位后授权状态同样为 `revoked`，但来宾在 `machine.reset()` 后未能重新关联
虚拟 AP（未撤权的 VFS 会话同样如此），因此其复位后的来宾侧探针未验证。

- [验证过程、命令及限制](report.md)
- [结构化运行记录](run.json)
- [逐会话固件、运行时、串口标记与证据 ZIP 哈希](evidence/virtual-device-summary.json)

完整认证、配对、云端触发执行、交互 WebREPL、其他机型、浏览器-WASM 来宾执行、真机与
常驻部署为 `NOT RUN`。
