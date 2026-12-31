# M5PaperColor-UserDemo PR #3 本地模式/存储交接修复评审报告

- 日期：2026-12-31（UTC）
- 结果：`PARTIAL`
- 工作类型：`pr_review`
- 条目：https://github.com/m5stack/M5PaperColor-UserDemo/pull/3
- 作者：`thomas-top`（m5stack 组织成员，英文）
- 状态：评审时 OPEN，0 条评论，0 条 review，尚未由 m5agent 回复；head `3efbc5d86b3cce70bc0eb76eb92900aee8a1c1c9`
- base：`b814b0358214c6be7760acc6141dfdd9efd7657c`
- 改动：9 文件，+917/-125，其中 `main/hal/storage/hal_storage.cpp` 为主体重写（+818/-67），
  另改 `app_server.cpp`、`local_photo_slideshow.cpp`、`app_manager.cpp`、头文件、README、
  M5GFX/M5Unified 子模块与 `dependencies.lock`

## 1. 背景

PR 目标为修复 PaperColor Max 连接热点后进入本地模式时并发访问 Flash/FAT 导致的设备重启：

1. 引入 APP/USB 存储所有权交接：recursive 存储锁、`hal_storage_app_lock/unlock`、USB
   write gate、WRITE(10) 排空、挂载只读验证、deferred mount 请求与 rollback。
2. 修复照片显示与幻灯片操作之间的锁顺序：`h_photos_display()` 不再持存储锁调用
   `displayPhotoByPath()`，而是短临界区 stat 后释放存储锁再进入相册互斥。
3. 挂载可用性只做只读验证，避免文件系统满（ENOSPC）阻断读取/删除。
4. 更新 M5GFX/M5Unified 子模块与 lockfile 到 0.3.3。

## 2. 代码级核对（code-level verification）

### 2.1 锁顺序

- `h_photos_display()` 和 `h_photos_upload()` 在进入 `displayPhotoByPath()` 前释放
  `hal_storage_app_lock()`（`main/apps/app_server/app_server.cpp:1649-1671`、
  `:1319-1329`）。
- `PhotoSlideshow` 所有路径保持相册锁→存储锁顺序（`displayPhoto()` / `scanPhotos()` 在
  `_album_mutex` 内取得 app 锁）；app_server 已无存储锁→相册锁的反向调用，ABBA 死锁路径被移除。
- `hal_storage_app_lock()` 递归深度由 `s_lock_depth` / `s_app_lock_depth` 维护，所有访问都在
  recursive mutex 内；失败路径回退深度并释放一次锁。
- `hal_storage_switch()` 在卸载 TinyUSB 设备驱动前先停止 write gate、排空 WRITE(10)，并对
  失败分支做 barrier/rollback；成功路径重建存储与驱动。

### 2.2 依赖更新

- `.gitmodules` 指向 `https://github.com/m5stack/M5GFX` 与
  `https://github.com/m5stack/M5Unified`。
- 子模块提交 `0ef95eeccf50cfc4bd477419a4617abc14f049f0`（M5GFX，Release 0.3.3）与
  `161dff312b44daf9ffc53d2522c5a26a935c63fd`（M5Unified，0.3.3）与上游 `0.3.3` tag 一致。
- `dependencies.lock` 中 `m5stack/m5gfx` 从 0.3.2 升到 0.3.3，hash 更新；manifest hash 更新。

### 2.3 发现的问题

1. **CI 格式检查失败（确定）**：`Formatting Check (./)` 在 commit `3efbc5d` 失败，仅报告
   `main/hal/storage/hal_storage.cpp`。clang-format 违规行包括 61-75、225、274、282、306、
   368、650、822-836、856、1117-1122 等；需对该文件执行仓库 `.clang-format` 格式化。
2. **WRITE(10) 活动标志残留（代码级边界）**：`tud_msc_is_writable_cb()` 在门控允许时置
   `s_usb_write10_active = true`；清零只在 `tud_msc_write10_complete_cb()`（WRITE(10) 状态阶段
   CSW 传输完成后）和 `tud_msc_scsi_complete_cb()` 的 `0x1A`（MODE SENSE(6)）分支。TinyUSB
   `msc_device.c` 在总线断开/复位时只重置协议状态，不调用这两个完成回调；`usb_event_cb()` 的
   `TINYUSB_EVENT_DETACHED/ATTACHED` 也不清该标志。若主机在 WRITE(10)/MODE SENSE 状态阶段
   前拔出或复位，后续 APP 交接会进入 `storage_drain_usb_write10()` 并等待 2 秒超时失败，
   本地模式存储访问将持续不可用，直到重启、重新枚举触发 MODE SENSE 或 `hal_storage_switch()`
   成功重建存储。建议在 DETACHED/总线复位时清标志，或确认超时后主机已不活跃时作废残留标志。

### 2.4 次要观察

- `storage_verify_app_mount()` 每次无嵌套 app 锁时都会执行 `stat`、`esp_vfs_fat_info` 和
  `opendir/closedir`，增加每请求开销但避免了 ENOSPC 误判。
- `send_file_locked()` / 上传处理在流式发送/接收期间持有 app 锁；旧实现也持锁完成同类操作，
  属于既有行为。
- `storage_mount_changed_cb()` 写 `s_mount_event_result` 未使用 `s_state_mux`，实际 mount 调用
  都在持有存储锁的路径上串行发生，风险较低。

## 3. 构建

- 工具链：本机 ESP-IDF `v5.5.5`；`idf.py set-target esp32s3 && idf.py build` 退出码 0。
- 产物：
  - `bootloader.bin` 21,296 B，SHA-256 `7e8fe358fb26c3bf0a09283a43907caf047e3ab6151b35b9df9aee4b27ca73b1`
  - `paper_color.bin` 3,806,704 B（`0x3a15f0`），SHA-256
    `cdfd183cad8fc9673de8a87a31352f810ecf1f025f47a2b1725455c2789b82e5`
  - `storage.bin` 6,291,456 B
- 16 MiB merged 镜像（bootloader@0x0、partition table@0x8000、app@0x10000、storage@0xa00000）：
  - 未改镜像 SHA-256 `355aa2e3f70c43bce15113085e4325c6cb11f3b9d7f8abb6e1401b35908bbcf1`
  - 仅替换 NVS 分区（0x9000..0xEFFF）后的测试镜像 SHA-256
    `01cea1359040dd554df2f1d3d24f5e09db782c2a2fdae6c2c91dc487cb5a9a48`；app、bootloader、
    partition table、storage 与未改镜像逐字节一致。

## 4. 虚拟设备运行时验证（virtual-device validation）

### 4.1 环境

本机 Device Service 实时设备列表包含 `papercolor`：`supported=true`、`creatable=true`、
`backend_ready=true`、`runtime=esp32sim`、`peripheral_status=simulated`、400×600 E Ink
Spectra 6、8 MiB PSRAM、16 MiB Flash，runtime commit `ae609f38`。没有 `papercolor-max` profile。

### 4.2 未改 PR 镜像

会话 `bbd3e1fd10284ca685bcc2f644cdd8cb` 启动到首启引导画面：
`[Autodetect] board_M5PaperColor`、`Display: board=28 rot=3 logical=600x400`、
`First boot guide display result: 1`、`Refresh complete`，随后固件按设计调用 `hal.powerOff()`，
会话以 `guest_poweroff` 结束；无 panic/assert。该次启动验证了 PR head 固件可被识别、初始化
显示与文件系统前流程，但无法进入第二启动的本地模式。

### 4.3 NVS 预置后的本地模式会话

为跳过首启引导的刻意关机，将 NVS 分区预置为 `first_boot_done=1`、`cur_mode=mode_1`、
`rotation=1`、`auto_slide=0`、`interval=60`、`boot_sound=1`、`prompt_sound=1`、`low_power=0`。
会话 `d0b98978a61b49a39185aab05859c4ea`，firmware/artifact ID 为上述
`01cea135...`，runtime identity 同 profile（binary SHA-256 `9aa658c4...`）。

观察：

1. 启动直接进入 `Started LOCAL mode`，`Settings loaded ... mode=mode_1`；
   `TinyUSB Driver installed on port 0`，`Slideshow: Init` 完成，Web 服务 22 条路由就绪。
2. 初始虚拟 SD 卡为空白 64 MB 介质，本地相册扫描到 0 张照片。
3. 通过 QOM 将 `/machine/board/sd` 的 `sd-card-present` 设为 `false`：固件切换存储介质，
   串口出现 `hal_storage: Mount start/Mount complete` 与 TinyUSB 驱动重新安装；相册随后
   扫描到 4 张 SPI Flash 照片。
4. 注入按键 `button a` tap：`Slideshow: Pending -> [1/4]: /data/imaged001.png` →
   `Settle OK → refreshing` → `Refresh start` → `Refresh complete`；抓帧 400×600 PNG
   SHA-256 `2e19fa2c59bdf85a035975d2af8456ca9014ebeb2a606f6a1b9bc61b3181d35a` 可见
   PAPER COLOR 照片。
5. QOM 重新插入 SD：再次完成存储切换和 TinyUSB 驱动重装，会话保持 `running`；
   `device-state.guest_progress.reset_count=0`，无 panic/assert/重启。

这些观察覆盖了 PR 对 `hal_storage_app_lock/unlock`、挂载验证、存储介质切换、TinyUSB
驱动重装与照片显示路径的运行时行为；但虚拟 profile 是经典 PaperColor（C151），不是
PaperColor Max。

## 5. CI 状态

- `Formatting Check (./)`：FAIL（run `52894828635`），仅 `main/hal/storage/hal_storage.cpp`
- `forward`：PASS
- 无其他检查；PR 仍 OPEN，0 评论。

## 6. 验证边界与未覆盖

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | PASS | ESP-IDF v5.5.5 esp32s3 构建通过 |
| virtual-device validation | PARTIAL | 经典 C151 本地模式启动、SD↔SPI 切换与照片显示通过；Max 路径与 USB 主机读写未覆盖 |
| hardware validation | NOT RUN | 无 PaperColor 实机；作者自测清单未复跑 |
| PaperColor Max / C164 | NOT RUN | 实时设备列表无 `papercolor-max` profile |
| USB MSC 主机读写/交接竞争 | NOT RUN | 虚拟 PaperColor 无 USB 主机 MSC 注入接口 |
| SoftAP 客户端 HTTP API | NOT RUN | 未在虚拟设备建立 SoftAP 客户端访问 |
| code-level verification | REVIEW | 主路径锁顺序与依赖核对；发现格式检查失败与 WRITE(10) 标志残留边界 |

## 7. 风险与回滚

- 未修改上游仓库、未关闭 PR、未 push 上游分支；仅发布一条英文评论。
- 未执行不可逆硬件操作；虚拟会话已停止并保留历史。
