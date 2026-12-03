# CoreS3-UserDemo #6 分析

## 1. 问题来源

- 条目：m5stack/CoreS3-UserDemo#6 "Intermittent crash entering CameraApp"
- 作者：Andersama（外部用户），2026-12-03 创建，单条 issue，无评论。
- 现象：进入 CameraApp 时偶发 `Guru Meditation Error: Core 0 panic'ed
  (Unhandled debug exception)` / `Debug exception reason: Stack canary watchpoint
  triggered (cam_task)`，backtrace 末端为 `cam_task`，栈顶为
  `esp_log_writev -> vfprintf -> uart_write`。

作者自己的判断：崩溃点 `cam_hal.c#L195` 说明相机驱动偏旧（v2.0.4 对 v2.2.0），
并引用 espressif/arduino-esp32#11672。

## 2. 根因

1. esp32-camera v2.0.4 `driver/cam_hal.c:35-39` 在未定义
   `CONFIG_CAMERA_TASK_STACK_SIZE` 时把 `cam_task` 栈设为 2 KB；Arduino 构建不走
   Kconfig，所以固定为 2 KB。
2. `cam_hal.c:195` 是 `ESP_LOGE(TAG, "FB-SIZE: %u != %u", ...)`。该分支只在
   DMA 交付帧长度与 `fb_size` 不一致时执行（进入相机最初几帧、丢帧、分辨率/格式
   切换时容易出现），因此是“偶发”。
3. `ESP_LOGE` 走 `esp_log_writev -> vfprintf -> stdio flush -> uart_write`，
   newlib 递归锁、队列创建与格式化缓冲都在 `cam_task` 栈上分配，2 KB 不够，
   触发 canary 看门狗（`EXCCAUSE 0x1`，`Stack canary watchpoint triggered
   (cam_task)`）。
4. 用户 trace 的源文件路径为
   `/Users/ficeto/Desktop/ESP32/.../esp32-arduino-lib-builder/components/esp32-camera/...`，
   即链接的是 Arduino-ESP32 的预编译 `libesp32-camera.a`，不是自己编译的 2.0.4
   源码；因此只改 `platformio.ini` 的 `lib_deps` 版本不会改变实际链接的归档。

## 3. 二进制核对

对两个归档的 `cam_hal.c.obj` 取 `.literal.cam_config`（`xTaskCreatePinnedToCore`
的参数常量池）：

| 归档 | sha256 | `.literal.cam_config+0x50` | 解释 |
| --- | --- | --- | --- |
| framework 3.20007.0 `tools/sdk/esp32s3/lib/libesp32-camera.a` | `f05ec6d6...bd952` | `00080000` = 2048 | 2 KB 栈，会崩 |
| 仓库 `lib/libesp32-camera.a` | `17fcd163...8a3df6e` | `00100000` = 4096 | 已修复 |

重定位表确认参数顺序：`+0x54 -> .rodata.cam_config.str1.1`（任务名
"cam_task"）、`+0x58 -> .text.cam_task`、`+0xc8 -> xTaskCreatePinnedToCore`，
`+0x50` 无重定位，就是栈深度立即数。`cam_config` 里的调用点为 `callx8`，
call8 窗口平移后 `a4 = usStackDepth`。

## 4. 上游修复

- esp32-camera PR #788（commit `181004ceb3`，2025-08-04）：`Kconfig` 与
  `cam_hal.c` 默认栈 2048 -> 4096。
- esp32-camera PR #787（commit `c1c0da435e`）：把 `cam_task` 里的
  `ESP_LOGW/ESP_LOGE` 换成轻量 `ESP_CAMERA_ETS_PRINTF(DRAM_STR(...))`。
- 两者进入 v2.1.1（2025-08-05 前后）；espressif/arduino-esp32#11672 于
  2025-09-10 由 me-no-dev 关闭，说明随后发布的核心版本才带新归档。
- 维护者 lbernstone 在 #11672 中明确指出：camera 库是预编译进 arduino-esp32
  归档的，改 sdkconfig 无效，必须换归档——与本仓库 README 的做法一致。

## 5. 本仓库现状

- `README.md:3-4`：`You may encounter the "cam_task canary ..." error, please
  consider replacing the libesp32-camera.a (under pio package folder) to
  lib/libesp32-camera.a`。
- `lib/libesp32-camera.a` 自初始提交起就在仓库里，即 4 KB 版本。
- `platformio.ini` 用 `platform = espressif32@6.1.0`（Arduino 2.0.7），核心自带
  的归档仍是 2 KB 版本。
- 代码细节：`src/pages/AppCamera/AppCamera.cpp:20` 调用
  `Model.CameraInit()` 但丢弃返回值；
  `src/pages/AppCamera/AppCameraModel.cpp:37-46` 在失败时只打印并返回 false。
  因此初始化失败时页面仍会进入，后续 `esp_camera_fb_get()` 一直失败。这与本次
  崩溃无关，只是可观测性缺口。

## 6. 虚拟设备执行

- 上传仓库自带 `firmware/M5StackCoreS3-UserDemo-V0.5-BO-20230601_0x0.bin`
  （artifact `89bc0eac...`），`POST /api/v1/firmware` 合成 16 MB 镜像
  （`c6ff56ce...`），`POST /api/v1/sessions` 以 `runtime=esp32sim` 启动。
- 串口（`console` 778 B / `usb-serial-jtag` 406 B）到
  `M5CoreS3 User Demo, Version: 0.5`；注入触摸 `(110,100)` 后打印
  `HomeMenu -> AppCamera`，画面为相机页（预览黑、GC0308 / LTR-553 标签正常），
  没有 `Camera Init Failed`，没有 canary panic。
- 另一次会话带 `camera_image_artifact_id`（320x240 P6 PPM，artifact
  `4248f8f8...`）试图驱动帧路径，但 guest 停在启动画面（帧 hash 长时间不变、
  串口无新增），未产生帧，故没有走到 `FB-SIZE` 分支。该停住现象未定位，不作为
  模拟器缺陷结论。
- 结论：虚拟设备只能证明“页面路径可进入、相机初始化成功”，不能复现这次
  栈溢出。

## 7. 回复要点（英文）

- 结论：已知的 `cam_task` 2 KB 栈溢出，`FB-SIZE` 日志路径触发；不是 demo 逻辑
  问题。
- 证据等级：code-level verification（两个归档的反汇编 + 上游提交）。
- 办法：按 README 替换 pio 包里的 `libesp32-camera.a`；或换到带
  esp32-camera >= 2.1.1 的 Arduino-ESP32 版本；改 sdkconfig 无效。
- 未覆盖：物理 CoreS3 复现、2 KB 构建下的运行时复现均为 NOT RUN。
