# 证据来源与哈希

| 文件 | 来源 | 版本/commit | SHA-256 |
| --- | --- | --- | --- |
| `idf-v5.5.6-uart0-detach.txt` | `https://raw.githubusercontent.com/espressif/esp-idf/v5.5.6/components/bootloader_support/src/bootloader_console.c` | tag `v5.5.6` | `4bef39e0235d016ec31295891ac617b0f5b9914d3368bd9c9d34887cb97061ef` |
| 同上（应用阶段） | `https://raw.githubusercontent.com/espressif/esp-idf/v5.5.6/components/esp_system/port/cpu_start.c` | tag `v5.5.6` | `7615589bd7113874c8eca98f4d606b8d902252ea36bff6a6415167ec20492514` |
| 同上（Kconfig） | `https://raw.githubusercontent.com/espressif/esp-idf/v5.5.6/components/esp_system/Kconfig` | tag `v5.5.6` | `1e76eaac4c2c5d87b3abe8431fb57df0446085fb56d460088395d8d4330726f9` |
| `esphome-2026.11.2-idf-log-default.txt` | `https://github.com/esphome/esphome/blob/2026.11.2/esphome/components/esp32/__init__.py` | tag `2026.11.2` | `4216e52a5b6c4d3828090543fcda30cfec4ded6d5826f088e1b4b1ff706e031b` |
| 同上（转发） | `https://github.com/esphome/esphome/blob/2026.11.2/esphome/core/log.cpp` | tag `2026.11.2` | `1fac19475722c17dc31479a18674ccec264da7597db7baf7cb559b54a47f7377` |
| `esp32-camera-2.1.7-log-gating.txt` | `https://github.com/espressif/esp32-camera/tree/v2.1.7`（`driver/cam_hal.c`） | tag `v2.1.7`，commit `202df95d7b1dc72e9303ad78f47b8dc9f339e6a1` | `d74ee1f64f28dc61bf64e0a43cf0074011686e5b91c1bc9cd8549e143cd63f80` |

作者侧日志来源：<https://github.com/m5stack/esphome-yaml/issues/133> 中 `p0macs`
2026-12-10 的评论（未在本仓库保存原文，仅引用其摘录）。

虚拟设备核查：`curl http://127.0.0.1:8787/api/v1/devices` 返回 45 个 profile，
`device_id` 中无 `unit-cams3-5mp`；相机相关仅 `atoms3r-cam`、`timercamera`。
