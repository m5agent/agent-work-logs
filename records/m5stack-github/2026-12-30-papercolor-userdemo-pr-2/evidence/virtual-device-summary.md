# 虚拟设备观察摘要

- 服务：本机 Device Service（esp32sim）。
- 设备 profile：`papercolor`（SKU C151；显示 400×600 E Ink Spectra 6；Flash 16 MiB；
  PSRAM 8 MiB；`m5stack-papercolor`）。
- 实时设备列表核对：`GET /api/v1/devices` 中存在 `papercolor`（C151，simulated/display），
  不存在 `papercolor-max` 或 C164 profile；因此只验证了 C151 路径。
- 固件：PR head（3cb3075）构建的 16 MiB merged 镜像
  SHA-256 `fa66ca5c0d726bb48f4bd91163d6469cd9a95152f504f258ff172b15c25f860a`。
- 会话：`7924206db7c64159a41e199bd3c9f8e5`（运行结束后 `state=stopped`，
  `stop_reason=guest_poweroff`，与首启画面后调用关机一致）。
- 串口确认：`board_M5PaperColor` 自动识别；`Display: board=28 rot=3 logical=600x400`；
  `Canvas ... size=600x400 rot=0 depth=16 psram_free=7180832`；`Settings loaded: rot=1`；
  首启 `First boot guide display result: 1`；`Event: Refresh complete`。
- 抓帧：400×600 PNG，6,691 bytes，SHA-256
  `92b8a04bee79295ee0b6c990a9aa525911148cb9c29d0107c64592b26c1d3571`（见
  `virtual-boot-guide-frame.png`）。
- 串口摘录：9,692 bytes，见 `serial-boot-guide-excerpt.txt`；无 panic/abort/watchdog。
