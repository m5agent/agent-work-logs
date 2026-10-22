# 公开社区固件通用下载与静态 intake

- 日期：`2026-10-22`
- 结果：`PASS`（下载/静态 intake；运行与真机 `NOT RUN`）
- 工作类型：`code_change`
- 问题来源：用户希望在后续碎片化固件审查中复用 M5Burner 公开下载能力
- 源码版本：`m5agent/m5stack-esp-emulator @ 27480c9ed0ed8ebb5bcdac18adc4e017fd9c8f4c`
- follow-up 源码版本：`m5agent/m5stack-esp-emulator @ 52eefb6`
- 环境：macOS Apple Silicon；公开 M5Burner API/CDN；无真机

## 结论

`fetch_firmware.py` 现在支持按公开 firmware ID 下载社区固件，而不是仅支持
内置 UIFlow2 设备。流程会：

- 读取 firmware detail；
- 在 detail 缺少 `visibility/status` 时合并当前版本历史；
- 只接受 `PUBLIC + PUBLISHED`；
- 可按 `deviceSlug/deviceCode` 验证支持设备；
- 将下载大小限制为 96 MiB；
- 计算 SHA256；
- 可选执行 ESP bootloader、partition、app descriptor 和 chip ID 静态分析。

实测确认了两种必须分开的状态：

- Cardputer ADV CSI Radar 2.0 可下载且静态镜像有效；
- StickS3 Open WiFi Scanner 1.1 的 metadata 为公开已发布，但派生 CDN URL
  当前返回 HTTP 404，因此不能记“下载成功”。

## 关键证据

- 平台测试：`118/118 PASS`；
- CSI Radar：`4,194,304 B`，SHA256
  `86a37d207c7a9f093db62e1218afccbf87cadc80a37085938919081fc63cf431`；
- CSI 分析：ESP32-S3、`app0`/`spiffs`/`coredump` 等分区有效、IDF `v5.5.4`、
  无 errors/warnings；
- Open WiFi Scanner：metadata 有效，但 CDN HTTP `404`；
- CoreS3 UserDemo 可下载，但静态分析发现没有标准 partition table，下载与
  镜像结构状态必须分开，结果为 `PARTIAL`；
- 所有二进制仅下载到 `/tmp`，未进入仓库。

## 文件

- `report.md`：实现、运行和边界
- `run.json`：结构化记录
- `evidence/intake-results.json`：两次实际下载尝试的摘要
- `evidence/test-results.txt`：平台回归结果
- `evidence/follow-up-results.json`：下载/静态有效性分层复测
- `evidence/test-results-follow-up.txt`：119 项回归结果

## 未覆盖项

- 社区固件运行验证：`NOT RUN`；
- 非 merged/分段镜像自动合成：`NOT RUN`；
- 真机：`NOT RUN`；
- 公开 metadata 不能证明 CDN 对象仍存在，本轮已实际观察到 404。
