# CoreS3-UserDemo #6 — cam_task stack-canary crash on CameraApp entry

- 日期：`2026-12-03`
- 结果：`PARTIAL`
- 工作类型：`issue_triage`
- 问题来源：https://github.com/m5stack/CoreS3-UserDemo/issues/6
- 源码版本：`m5stack/CoreS3-UserDemo@b429684`
- 已发回复：https://github.com/m5stack/CoreS3-UserDemo/issues/6#issuecomment-7390312741
- 环境：macOS host；本机 Device Service `cores3` profile（`esp32sim`，
  commit `4b3dc9c5`）；PlatformIO framework-arduinoespressif32 3.20007.0
  （Arduino-ESP32 2.0.7）；无物理 CoreS3。

## 结论

issue 报的间歇性 `Guru Meditation ... Stack canary watchpoint triggered (cam_task)`
是 esp32-camera 驱动里 `cam_task` 栈溢出，不是 CoreS3-UserDemo 的业务逻辑缺陷。
崩溃点 `cam_hal.c:195` 正是 `ESP_LOGE("FB-SIZE")`，日志路径
`ESP_LOGE -> esp_log_writev -> vfprintf -> uart_write` 比 `cam_task` 分到的
2 KB 栈更深；只有 DMA 送来长度与 `fb_size` 不符的帧（进相机头几帧）才会走到该分支，
所以表现为“有时”崩。

用户在 issue 里链接的 lib-builder 路径说明实际链接的是 Arduino-ESP32 预编译
`libesp32-camera.a`。反汇编核对：framework 3.20007.0 的 esp32s3 归档在
`xTaskCreatePinnedToCore` 处传 `usStackDepth=0x800`（2048），而仓库自带
`lib/libesp32-camera.a` 同样调用点传 `0x1000`（4096）。上游 esp32-camera
2.1.1 已把默认栈改为 4096 并把 `cam_task` 内的 `ESP_LOGx` 换成
`ESP_CAMERA_ETS_PRINTF`（PR #787/#788），对应 espressif/arduino-esp32#11672。
仓库 README 顶端已经写明这条替换办法，修复版归档也已在仓库里。

## 关键证据

- 归档反汇编：`evidence/framework-3.20007.0-cam_config-literals.txt`
  中 `.literal.cam_config+0x50 = 00080000`（2048），`+0x54`/`+0x58` 分别重定位到
  `cam_task` 名字字符串与 `.text.cam_task`，`+0xc8` 重定位到
  `xTaskCreatePinnedToCore`；`evidence/repo-lib-cam_config-literals.txt`
  同位置为 `00100000`（4096）。
- 源码：esp32-camera v2.0.4 `driver/cam_hal.c:38` `#define CAM_TASK_STACK (2*1024)`，
  `:195` 为 `ESP_LOGE(TAG, "FB-SIZE: ...")`，与 issue 的 backtrace 行号一致。
- 仓库现状：`README.md:3-4` 给出替换 `libesp32-camera.a` 的说明；
  `lib/libesp32-camera.a` 已带 4 KB 版本（sha256 见 run.json）。
- 虚拟设备：`cores3`/`esp32sim` 起仓库自带 V0.5 镜像可通过 HomeMenu 进入
  `AppCamera`（console 出现 `HomeMenu -> AppCamera`，未出现
  `Camera Init Failed`、未 panic），但该镜像不触发 FB-SIZE 分支，所以不构成
  对崩溃的复现。

## 文件

- `report.md` — 完整分析、命令、证据边界
- `run.json` — 结构化记录
- `evidence/` — 两个归档的反汇编片段、串口输出、虚拟设备画面

## 未覆盖项

- 物理 CoreS3 上重复进入 CameraApp 的复现：`NOT RUN`（本机无设备）。
- 2 KB 构建下的崩溃复现：`NOT RUN`。让 `cam_task` 走到 `FB-SIZE` 分支需要
  短帧/DMA 长度不符；虚拟设备注入相机图像的那次会话停在启动画面（未定位），
  没有产生不匹配帧。
- PIO 默认构建到底链接 registry 源编译的 esp32-camera 还是 framework 预编译
  归档：`REVIEW`，未在本次重建中确认；用户 trace 的 lib-builder 路径属于
  后者。
