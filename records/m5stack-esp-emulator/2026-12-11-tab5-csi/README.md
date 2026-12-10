# Tab5 SC2356 CSI 数字采集

任务为 TAB5-01 的 CSI 实现与设备本地验证。Tab5 的 SC2356 经 CAM_RST、
SCCB、CSI Bridge 和 DW-GDMA 为 ESP-IDF 相机驱动交付传感器数据。

| 层级 | 结果 |
| --- | --- |
| 构建 | PASS，ESP-IDF v5.5.5、SC202CS 2.0.1、SCCB 0.0.9 |
| 传输与数据 | PASS，virtual-device validation，两个图案各三帧 1280×720 RAW8，来宾 CRC32 与 SHA-256 逐帧匹配 |
| 原版预览 | PARTIAL，M5TabOS 0.9.2 到达 Camera 与传感器探测，首个相机帧未到达 |
| 物理与画质 | NOT RUN，DPHY 电气、光学、ISP 画质、统计和 JPEG 均在本轮验收之外 |

- [报告](report.md)
- [执行记录](run.json)
- [摘要证据](evidence/tab5-csi-summary.json)

合并 Flash SHA-256 为
`3720fe7d864464c157787ee3f0ea37147ab9e19aa5288db872afb42d1348093d`。
运行时源提交为 `6becb4855e32016c284f9ee695c1f9f27b9b21b7`。
