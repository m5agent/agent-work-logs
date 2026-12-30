# 构建摘要

- 主机：macOS
- 工具链：ESP-IDF `v5.5.5`（`git describe --tags` = `v5.5.5`）
- 说明：PR README 目标工具链为 `v5.5.7`；本机 `v5.5.7` 安装缺少 esp32s3 xtensa 工具链，
  因此使用本机可用的同系列 `v5.5.5` 完成构建验证。
- 命令：

```bash
idf.py set-target esp32s3
idf.py build
```

- 结果：exit 0，`Project build complete`
- 产物：
  - `paper_color.bin`: `0x39fe40` bytes（3,800,640 B）
    SHA-256 `5464202f992a6ead6db383a13c0f147bb314957a54f95a379571d5e7c6b4428b`
  - app 分区 `0x9f0000`（10,420,224 B），剩余 `0x6501c0`（64%）
  - 16 MiB merged 镜像（bootloader@0x0、partition-table@0x8000、app@0x10000、
    storage@0xa00000）：16,777,216 bytes
    SHA-256 `fa66ca5c0d726bb48f4bd91163d6469cd9a95152f504f258ff172b15c25f860a`
- 告警摘录：`app_server.cpp` `httpd_uri` 初始化、`hal_storage.cpp` `spi_bus_config_t`
  初始化与未使用 `retry`、`app_manager.cpp` 未使用 `g_ap_auto_off_timer`；无编译错误。
