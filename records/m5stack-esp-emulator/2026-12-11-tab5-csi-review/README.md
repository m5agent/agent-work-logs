# Tab5 SC2356 / P4 CSI 独立评审与合并

- 运行时 PR [esp32sim#62](https://github.com/m5agent/esp32sim/pull/62) → 合并
  `505246cfd0cc42090f537bedc526004b29769efb`，tag `m5-milestone-tab5-csi-20261211`。
- 平台 PR [m5stack-esp-emulator#460](https://github.com/m5agent/m5stack-esp-emulator/pull/460)
  → 合并 `f8419d1c2e0ee3df6df8d4ee6d514321b43c9692`，锁钉到上述合并提交。
- 结论：CSI 夹具两图三帧 CRC32/SHA-256 通过、无 FIFO stall；默认 Tab5 UIFlow2
  启动到在线主页且云授权 `granted`；M5TabOS Camera 仍 `PARTIAL`。
- 关键判断：`sha_hal_wait_idle` 是 P4 SHA DMA 未接线；Camera 卡点在 esp_video
  启流段（CSI 启动 → ISP 启动 → 传感器 S_STREAM）。

文件：[report.md](report.md) · [run.json](run.json) ·
[evidence](evidence/)（两图复跑摘要、默认 UIFlow2 摘要与截图）
