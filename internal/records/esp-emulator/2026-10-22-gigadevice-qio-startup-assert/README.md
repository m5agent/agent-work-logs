# QEMU GigaDevice QIO 启动断言修复

- 日期：`2026-10-22`
- 结果：`PASS`（模拟器启动路径）；真机 `NOT RUN`
- 工作类型：`code_change`
- 源码版本：`esp-emulator @ 297aac5`，QEMU baseline `da100c909249926b9f4458f18e4f2d216d08f51a`

## 结论

多份社区 S3 固件在启动时调用 `esp_flash_init_default_chip()`，QEMU 的 GigaDevice GD25Q64 模型没有实现 status register 2 的 QIE 位，导致 QIO 使能失败并在 `startup_funcs.c:118` 断言重启。

补上 GD25Qxx 的 `RDSR2(0x35)` / `WRSR2(0x31)` 语义后，Bruce 和 WiFi CSI Radar 不再触发该断言。WiFi CSI Radar 已进入应用并渲染出 `No networks.` 界面。

## 关键证据

- 修复前：`qio_mode: Failed to set QIE bit` 后立即 `startup_funcs.c:118` 断言。
- 修复后：Bruce 不再断言，继续进入 LittleFS/SD 初始化路径。
- 修复后：WiFi CSI Radar 不再断言，完成板型探测并输出有效非黑界面。
- 同版本回归矩阵：CoreS3 UserDemo、StopWatch User Demo、WiFi CSI Radar 均无 QIO/断言错误；Bruce 和 AdvanceOS 也越过原断言，分别暴露 LittleFS 和整数除零问题。
- `qemu-system-xtensa` 重建成功；QEMU profile 测试 `13/13`、Device Service 测试 `28/28` 通过。
- 补丁反向应用检查通过，说明当前 QEMU 工作树与记录 patch 一致。

## 文件

- `report.md`：根因、修复和后续问题
- `run.json`：结构化验证记录
- `evidence/sticks3-bruce-serial.log`：Bruce 修复后串口
- `evidence/cardputer-adv-csi-serial.log`：WiFi CSI Radar 修复后串口
- `evidence/cardputer-adv-advanceos-serial.log`：另一条独立异常样本
- `evidence/cardputer-adv-wifi-csi-radar.png`：修复后应用画面
- `evidence/qio-fix-regression-results.json`：5 个固件的同版本回归结果
- `evidence/cores3-userdemo-after-qio-fix.png`
- `evidence/stopwatch-userdemo-after-qio-fix.png`

## 未覆盖项

- 未做真机验证。
- Bruce 修复后仍因 LittleFS/分区内容不完整继续报错，需要单独处理镜像布局或客户端 Flash 写路径。
- AdvanceOS 断言消失后出现 `IntegerDivideByZero`，是下一层应用/外设问题，尚未修复。
