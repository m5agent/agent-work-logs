# StickS3 固件身份与板级能力证据

- 采集时间：2026-09-21（Asia/Shanghai）
- 来源：设备中心只读命令 `read_flash`（无烧录、无写入）、公开固件仓库源码
- 脱敏：已移除内网端点与节点标识

## 1. 应用描述符（读 flash 0x10000，256 字节）

```
magic    = 与 esp_app_desc_t 一致
version  = V2.5.3
project  = micropython
date     = Sep 11 2026
idf      = v5.5.4-dirty
```

说明：应用层名称 `micropython` + 版本 `V2.5.3`，与 UIFlow2 固件公开版本一致。

## 2. 分区表（读 flash 0x8000）

| 分区 | 类型 | 偏移 | 大小 |
| --- | --- | --- | --- |
| nvs | data/nvs | 0x9000 | 0x6000 |
| phy_init | data/phy | 0xf000 | 0x1000 |
| factory | app | 0x10000 | 0x531000 |
| sys | data | 0x541000 | 0x100000 |
| vfs | data | 0x641000 | 0x1be000 |

`sys`、`vfs` 首扇区为 littlefs 魔数（`littlefs` 字符串可见）。

## 3. 镜像

- 名称：`uiflow2-sticks3-v2.5.3-wifi.bin`
- 大小：8 384 512 字节
- SHA256：`b07b78f17a342a0b3b5a62d46a6a2b64273ed088d7d60a5a5cd090da93a95e65`
- 说明：官方 stock 镜像，仅 NVS 分区被改写以预置测试网络（依据 artifact metadata）

## 4. 板级能力（源码级）

| 事实 | 位置 | 结论 |
| --- | --- | --- |
| UART REPL 关闭 | `m5stack/boards/M5STACK_StickS3/mpconfigboard.h:13` `MICROPY_HW_ENABLE_UART_REPL (0)` + `m5stack/main.c:135` `uart_stdout_init()` | MicroPython 控制台/`print()` 仅在原生 USB-CDC |
| LVGL 关闭 | `m5stack/boards/M5STACK_StickS3/mpconfigboard.cmake:10` `set(MICROPY_PY_LVGL 0)` | 无 `lv`/`lvgl` 模块 |
| m5ui 未冻结 | 仅 8 个板卡 manifest 引入 `libs/m5ui/manifest.py`（Core2/CoreS3/Dial/StackChan/StopWatch/Tab5/Tough/ToughC5） | StickS3 上 `import m5ui` 失败 |
| 镜像内字符串 | `strings` 全量扫描 | `m5ui` 仅命中 `M5UiFlow`；`LVGL`/`font_montserrat_*` 0 命中 |
| 字体集 | `mpconfigboard.cmake` FONT_* | Montserrat 12/14/16/18/24/40/44/48 + Alibaba CN24/JA24/KR24 |
| IR 引脚 | `m5stack/libs/hardware/ir.py` 引脚表 `M5StickS3: (42, 46)` | rx=42，tx=46，支持收发 |
| 冻结的 lv_utils | 镜像字符串含 `lv_utils/__init__.py`、`lv_utils/lv_utils.py`；`libs/lv_utils/__init__.py:5` `import lvgl as lv` | 与「LVGL 关闭」矛盾，该模块在 StickS3 上必然 import 失败 |

## 5. 固件版本主张的核对

- `m5stack/version.txt = V2.5.3`；`git describe` 显示 `release/2.5.3-14-g<sha>`；本地 tag 最新为 `release/2.5.3`
- 结论：设备已刷 **最新公开 release 版 UIFlow2（V2.5.3）**
