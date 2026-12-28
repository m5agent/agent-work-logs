# 合入跨设备固件绑定修复后的原生复测

2026-12-28 · virtual-device validation · 仅限本次原生 Device Service 和另列的命令行对照。

本轮独立服务使用部署候选源码 `e2d5e0d4c783dfc75d46540a72ea8d45b09076ae`。运行时使用 [esp32sim 34bbe61f](https://github.com/m5agent/esp32sim/commit/34bbe61f3d6f1f06a0e7b1b77314521205d61a97) 加现有控制台服务补丁。[逐会话摘要](native-apps-summary.json) 列出服务模块、二进制和补丁的 SHA-256、原始固件及 Flash 哈希、ROM、板型、内存、输入、串口标记和取证结果。时间均指客体时间。

| 原版应用 | 时间与复位 | 结果 |
| --- | --- | --- |
| [#496](https://github.com/m5agent/m5stack-esp-emulator/issues/496) Atom Lite · FakeOBD | 65.1225 秒，0 次 | PASS。蓝牙与命令菜单启动，串口回报状态 4 次，清除再恢复 P0133，RGB 更新 104 次 |
| [#497](https://github.com/m5agent/m5stack-esp-emulator/issues/497) StickS3 · Kamerton 0.5.3 原快照 | 65.0200 秒，0 次 | PASS。启动 FIFO，零传感器告警，振动页 [0.08](497-before.png) → [0.61 mm/s](497-after.png) |
| #497 同一原版 BIN 重新补齐 | 65.0602 秒，0 次 | PASS。启动 FIFO，零传感器告警，振动页 [0.08](497-fresh-before.png) → [0.61 mm/s](497-fresh-after.png) |
| [#490](https://github.com/m5agent/m5stack-esp-emulator/issues/490) Tab5 · Breezy Island Holiday 4.1.0 | 65.0214 秒，8 次 | FAIL。仍有 8 次 `Store access fault`，未见先前的 JPEG 解码超时 |
| [#495](https://github.com/m5agent/m5stack-esp-emulator/issues/495) CoreS3 · Missing Lover 2009 1.0.0 | 65.1004 秒，12 次 | FAIL。空 Port A 仍报告 12 次 `FACES 0x08 detected` 和 12 次 `StoreProhibited` |

## 复测步骤

1. 原合并镜像从偏移 0 开始，末尾用 0xFF 补至目标 Flash 大小。另跑一次 #497 审查时的 Flash 快照，仅偏移 0x9000、0xD000 的两个 4 KiB 扇区与重新补齐版有差异。通过独立 Device Service 的 `/api/v1/artifacts`、`firmware/import`、`sessions` 导入并启动。分别选用 `atom-lite`、`sticks3`、`tab5`、`cores3`，均使用 `runtime=esp32sim`，不挂接外置 Unit。
2. #496 在 2 至 8 秒每秒通过会话的 `/console` 写入 `s f s n s f s` 中的单个字符，无空格或换行。检查串口的 BLE、Bluetooth、Commands、Connected 和 P0133 标记，读取 QOM 的 LED 更新数。
3. #497 在第 3、6 秒附近依次轻按 A、B，约第 12 秒记录振动页基线。第 15 秒施加 (0.25, 0, 0.85) g，第 16、17、18 秒各施加一组变化的加速度，约第 20 秒再次取帧。每组通过会话 `/input` 提交 8 次 IMU 输入，X 轴从 −0.5 g 开始交替为 ±0.5 g，Y 轴为 0，Z 轴为 1 g，陀螺仪三轴均为 0，`settle_seconds=0`，每次请求完成后主机等待 40 ms。此后第 32 秒施加 (−0.75, 0, 0.85) g，约第 33 和 52 秒各按 B 换页，再各做三组输入并恢复到该值。末次 QOM 读数与设置相符。表中读数仅来自最初两帧，用于确认响应，未做真实振动标定。
4. 轮询 `guest_progress.virtual_time_ns` 至 65 秒以上。取同一会话的串口、可用屏幕、复位计数和 QOM。五个新会话均先取证 ZIP 并验证 CRC，再用 `DELETE ?purge=0` 停止，另核对 ZIP 清单中的会话、镜像、文件尺寸和哈希。已确认全部停止并关闭独立测试服务。上一轮的脚本异常、重测和证据单独保留。

### #496 单独的控制器对照

每次从全新 Flash 副本启动同一二进制及 ROM。以下命令中的路径由复现者提供。

```sh
esp32sim --chip esp32 --board m5stack-atom-lite --flash-image "$FLASH" \
  --boot rom --rom "$ROM" --no-dump --debug ble --max-seconds 65
```

65 秒无输入对照记录到 1,378 次 FFF0 ADV_IND、200 个扫描窗口和 104 帧 RGB。将运行时长改为 10 秒并追加 `--script uart.script`，用[同序列 UART0 输入](uart.script)得到 196 次 ADV_IND、28 个扫描窗口和 13 帧 RGB。控制器事件只证明虚拟控制器路径，未验证外部对端、GATT、射频或实机。#490 与 #495 仅复测原版应用，未测试升级 SDK 后重建的固件。
