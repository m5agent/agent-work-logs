# M5PaperColor-UserDemo PR #3 本地模式/存储交接修复评审

- 日期：`2026-12-31`
- 结果：`PARTIAL`（`build` + `virtual-device validation`（C151 经典款）+ `code-level verification`；PaperColor Max、实机与虚拟 USB MSC 读写 NOT RUN；CI Formatting Check 失败）
- 工作类型：`pr_review`
- 问题来源：https://github.com/m5stack/M5PaperColor-UserDemo/pull/3
  「fix: prevent device reboot when entering local mode and update M5GFX and M5Unified to v0.3.3」，
  作者 `thomas-top`（m5stack 组织成员），英文，OPEN；评审时 comments / reviews 为 0 / 0，CI `Formatting Check (./)` 失败
- 源码版本：head `3efbc5d86b3cce70bc0eb76eb92900aee8a1c1c9`（2 commits；base `b814b0358214c6be7760acc6141dfdd9efd7657c`；9 文件，+917/-125）
- 环境：macOS 主机；ESP-IDF `v5.5.5`；本机 Device Service `papercolor` profile（esp32sim `m5stack-papercolor`，400×600 E Ink Spectra 6，8 MiB PSRAM，16 MiB Flash，runtime commit `ae609f38`）；无实机

## 结论

PR 围绕 USB MSC 与 APP 文件系统互斥重写了存储交接：APP 侧改为 recursive 互斥的
`hal_storage_app_lock/unlock`，USB 侧增加 write gate、WRITE(10) 排空、挂载验证和异步
mount 请求；`h_photos_display()` 改为先在短临界区 stat 再释放存储锁调用
`displayPhotoByPath()`，解决了旧代码的存储锁→相册锁反向加锁顺序。源码审查未发现该主路径的
阻塞逻辑缺陷；M5GFX/M5Unified 0.3.3 子模块引用与官方 tag 一致。

但 PR 当前不能直接合入：GitHub Actions `Formatting Check (./)` 失败，仅报
`main/hal/storage/hal_storage.cpp` 未通过 clang-format（如 61-75、225、274、282、306、368、
650、822-836、856、1117-1122 行）。另有一处代码级边界情况：`s_usb_write10_active` 在
`tud_msc_is_writable_cb()` 置位，只在 `tud_msc_write10_complete_cb()` 或
`tud_msc_scsi_complete_cb(0x1A)` 清零；若主机在 WRITE(10)/MODE SENSE 状态阶段前断开或复位，
TinyUSB 不会回调完成函数，`TINYUSB_EVENT_DETACHED` 也未清该标志，后续
`storage_drain_usb_write10()` 会等待 2 秒后拒绝 APP 交接，使本地模式存储访问持续失败直到重启
或切换介质。

## 关键证据

- 构建：ESP-IDF `v5.5.5`，`idf.py set-target esp32s3 && idf.py build` 通过；
  `paper_color.bin` 3,806,704 B（`0x3a15f0`）；16 MiB 未改 merged 镜像 SHA-256
  `355aa2e3f70c43bce15113085e4325c6cb11f3b9d7f8abb6e1401b35908bbcf1`。
- 虚拟 C151：未改镜像首次启动按自身逻辑显示首启引导后 `hal.powerOff()`（`guest_poweroff`，
  session `bbd3e1fd10284ca685bcc2f644cdd8cb`）。使用仅修改 NVS 分区（`first_boot_done=1`,
  `cur_mode=mode_1`, `rotation=1` 等）的 merged 镜像
  `01cea1359040dd554df2f1d3d24f5e09db782c2a2fdae6c2c91dc487cb5a9a48`（app/bootloader/
  partition/storage 字节与 PR 构建一致）启动：进入 LOCAL 模式，TinyUSB 驱动安装，Web 服务
  22 条路由就绪；QOM 弹出虚拟 SD 后完成 SD→SPI Flash 存储切换并重新安装 TinyUSB 驱动，
  扫描到 4 张照片，按键触发 `/data/imaged001.png` 显示（`Refresh start`→`Refresh complete`，
  400×600 帧 SHA-256 `2e19fa2c59bdf85a035975d2af8456ca9014ebeb2a606f6a1b9bc61b3181d35a`）；
  重新插入 SD 后再切回 SD，`reset_count=0`，无 panic/assert/重启。
- 依赖：M5GFX `0ef95eeccf50cfc4bd477419a4617abc14f049f0` 与 M5Unified
  `161dff312b44daf9ffc53d2522c5a26a935c63fd` 均为上游 `0.3.3` tag；`dependencies.lock`
  m5gfx 版本与 hash 为 0.3.3。

## 文件

- `report.md`：完整评审报告、代码位置与边界
- `run.json`：结构化记录
- `evidence/build-summary.md`：构建环境、命令与产物哈希
- `evidence/virtual-device-summary.md`：虚拟 PaperColor 会话观察与限制
- `evidence/serial-excerpt.txt`：脱敏后的关键串口摘录
- `evidence/local-photo-frame.png`：虚拟设备显示的照片帧（400×600）
- `evidence/code-review.md`：锁顺序、依赖与代码级边界核对

## 未覆盖项

- `hardware validation`：NOT RUN。无 PaperColor 实机，作者的实机自测清单未复跑。
- PaperColor Max / C164 路径：NOT RUN。本机实时设备列表只有经典 `papercolor` profile，
  无 `papercolor-max`；`applyModelDefaultAlbum()`、Max SDMMC/PM1 路径未在虚拟设备执行。
- 虚拟 USB MSC 主机读写与交接：NOT RUN。PaperColor esp32sim 未提供虚拟 USB 主机/MSC
  报文注入接口，仅观察到 TinyUSB 驱动安装与描述符；主机 WRITE(10)、MODE SENSE 门控、
  拔出/重连竞争未在虚拟设备复现。
- SoftAP 客户端侧的 HTTP 上传/删除/列表接口：NOT RUN。虚拟会话中服务已启动，但本次未通过
  虚拟 SoftAP 客户端访问这些路由；仅以本地模式内部访问和存储切换作为运行时验证。
- 未关闭 PR、未修改或 push 上游仓库。
