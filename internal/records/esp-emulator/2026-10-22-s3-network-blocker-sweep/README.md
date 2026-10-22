# ESP32-S3 官方 UIFlow2 网络前置阻塞实测

- 日期：`2026-10-22`
- 结果：`PARTIAL`（5 台设备完成结构化分类；WiFi/BLE 均 `NOT RUN`）
- 工作类型：`code_change`
- 问题来源：继续推进非 Tab5 热门设备的 WiFi/BLE 移植，并找出下一批可落地设备
- 源码版本：`m5agent/m5stack-esp-emulator @ fcdbca7`
- 环境：macOS Apple Silicon；`esp-emu 0.50.0`；UIFlow2 `v2.5.3`；无真机

## 结论

Cardputer ADV、StackChan、PaperColor、PaperMono 和 StamPLC 的官方 UIFlow2
基础镜像在替换为 WiFi probe 后，仍于 Python 脚本执行前停在
`i2c.master: this port has not been initialized`。5/5 均未出现
`UIFLOW_WIFI_CONNECTED` 或 `UIFLOW_WIFI_RESULT: PASSED`。

因此这些结果不能归类为 WiFi/BLE FAIL。设备矩阵已从泛化的
`unverified` 收紧为 `board-init-blocked`。下一层工作必须补齐真实板级
I2C/器件状态，而不是继续调整 radio profile。

## 关键证据

- Cardputer ADV：8 MiB，测试镜像
  `2e62b748fefbc8570cd3cc8dbe00f959368631c395fbb78ae773bad37c37544c`；
- StackChan：16 MiB，测试镜像
  `69d978d9952b5e133f4e9fbfbf226e13a02d5b12ba555a42706dba7ff8fbb4c9`；
- PaperColor：16 MiB，测试镜像
  `745be86c1726b1f048a4bc4f12a2511e4394ec3e714136933f101781f3e7fb40`；
- PaperMono：16 MiB，测试镜像
  `bc6b4ac4d526e4a745b6ccee3b94aa3f4df5884a9158184c9bcf890acb75273a`；
- StamPLC：8 MiB，测试镜像
  `c84b509d8cd338156f48e533f4add1bd1bd8acd08a8de3ca16eae186e2e14cbf`。

平台测试 `113/113 PASS`，runtime coverage 与 peripheral catalog 均通过。

## 文件

- `report.md`：执行、归因和后续路线
- `run.json`：结构化记录
- `evidence/results.json`：逐设备哈希与检查结果
- `evidence/serial-tails.txt`：实际串口尾部

## 未覆盖项

- 5 台设备的 WiFi/BLE：`NOT RUN`，被 pre-Python 板级初始化阻塞；
- 其他 S3 设备的扩展测试：`NOT RUN`；
- 真机：`NOT RUN`。
