# StickS3 / StopWatch 刷入 UART-REPL 固件并验证串口 REPL 报告

## 背景

- 来源：用户要求把已构建好的 `MICROPY_HW_ENABLE_UART_REPL=1` 固件烧到硬件区两台设备
  （StickS3、StopWatch），并「试试能不能写入程序进行测试」。
- 现象：两块板出厂 UIFlow2 v2.5.3 的 `mpconfigboard.h` 里 `MICROPY_HW_ENABLE_UART_REPL (0)`，
  设备侧只有 USB 上的 REPL，因此用户体感是「似乎只能通过 USB 控制」。
- 目标：实机烧录 → 验证 UART REPL 生效 → 通过串口写入并执行 MicroPython 程序 → 更新设备备注。

## 结论

- 状态：`flash` = PASS，`transport` = PASS，`device_response` = PASS，`data_behavior` = PASS，
  `visual_or_physical` = PARTIAL。
- **治具串口链路 = DUT UART0**。这是一条由「改前失败 / 改后成功」对照得出的结论：
  出厂镜像上 `repl_exec` 报 `not_micropython`（`ESP_ERR_NOT_FOUND`），刷入 UART-REPL 固件后同样操作直接返回 stdout。
- 刷完之后**可以通过串口写入并运行程序做测试**：多段代码经 Raw REPL 下发并回读 stdout，读到了真实的
  芯片频率、内存、IMU、电压、显示尺寸与模块可用性。
- 两块板的 `machine.UART(0)` 都不可打开（只剩 UART1），说明 UART0 已被 REPL 占用，UART0 REPL 确实启用。

## 证据

### 改动（与构建记录相同）

```diff
-#define MICROPY_HW_ENABLE_UART_REPL         (0)
+#define MICROPY_HW_ENABLE_UART_REPL         (1)
```

产物：StickS3 `sha256 411305db…e13fd` / 8,384,512 B；StopWatch `sha256 61c3a523…d6868` / 16,773,120 B。

### 烧录

| 对象 | 中台任务 | artifact | 地址/波特率 | flash_ms | 设备回报 SHA-256 | 任务终态 |
| --- | --- | --- | --- | --- | --- | --- |
| StickS3 | `task-129b76b65ece4d96` | `fw-d17892d9235a409f` | 0 / 115200 | 126,896 | `411305db…e13fd` | passed |
| StopWatch | `task-2714ae1a60c94634` | `fw-1b04a056a6a44d80` | 0 / 115200 | 241,361 | `61c3a523…d6868` | passed |

两次都 `rebooted=true`，并成功 `monitor_open`。

### 改前 / 改后 对照探测

| 时间 (UTC) | 对象 | 操作 | 结果 |
| --- | --- | --- | --- |
| 09:51:56 | StickS3 | 出厂镜像上 `repl_exec` | **failed**，`error_code=not_micropython`，`ESP_ERR_NOT_FOUND` |
| 09:51:~ | StopWatch | 出厂镜像上 `repl_exec` | **failed**，`error_code=not_micropython`，`ESP_ERR_NOT_FOUND` |
| 10:02:10 | StickS3 | UART-REPL 镜像上 `repl_exec` | passed，`{"openable_uart":[1],"version":"3.4.0; MicroPython 78ff170de9-dirty on 2026-09-21"}` |
| 10:02:18 | StopWatch | UART-REPL 镜像上 `repl_exec` | passed，输出同上 |

### 写入并执行程序（节选）

```text
StickS3   PROBE  framework=M5 ok, free_mem=8,291,520, IMU accel=(0.3,-0.1,1.0) g,
                 battery=4.082 V, lvgl/m5ui 不可导入（该板未启用 LVGL）
StickS3   DISP   M5.begin(); M5.Display 尺寸 = 135x240
StopWatch PROBE  framework=M5 ok, free_mem=7,893,776, IMU accel=(0.0,-0.1,-1.0) g,
                 battery=4.844 V, lvgl 可导入, m5ui 可导入
StopWatch DISP   M5.begin(); M5.Display 尺寸 = 468x468
```

执行 `M5.Display` 绘制（`print` 文字、`fillRect`）后拍照，StickS3 的圆屏能看出发光与文字条带
（`evidence/sticks3-display-after-repl.jpg`）。StopWatch 的治具相机画面过暗、只看到背面与指示灯，
因此屏幕内容记为 PARTIAL（`evidence/stopwatch-display-after-repl.jpg`）。

### 设备备注更新

两台设备的 `target.notes` 已改写为 UART-REPL 构建信息（artifact id、SHA-256、REPL 参数说明、
NVS 预置说明），`config_version` 分别为 2655 / 2702；Lease 释放后节点回到 `idle`、`allocatable=true`
（`evidence/lease-release.json`）。

## 环境与命令

- 中台：内部 Device Test Center（标识已脱敏）；两台目标节点与治具均已脱敏。
- 任务体使用的是 Skill 里的高层接口：`POST /api/v1/tasks`，类型 `flash_and_smoke_test` 与 `repl_exec`，
  全程带 `X-Device-Lease` + `lease_id`，未使用低层命令接口，未直接操作治具 GPIO。
- 固件经由 `POST /api/v1/artifacts` + `PUT .../content` 上传，服务端回读的 sha256/size/kind 与本地一致后才烧录。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | PASS | 见同日构建记录（两次 `pack_all` 退出码 0） |
| flash | PASS | 两次烧录任务 passed，设备回报 SHA-256 与产物一致，`rebooted=true` |
| transport | PASS | 改前 `not_micropython`、改后同链路返回 stdout；`machine.UART(0)` 被占用 |
| device_response | PASS | Raw REPL 回读 `version` / `freq` / `mem_free` 等真实值 |
| data_behavior | PASS | IMU 加速度约为 1 g、电池与 VBUS 电压为合理量级、显示尺寸与板型匹配 |
| visual_or_physical | PARTIAL | StickS3 屏可读；StopWatch 相机过暗，未取得屏幕内容 |

## 验证边界

- 两块板出厂镜像默认没有 UART REPL，所以无法在刷机前用同一条链路抓到应用日志做「刷前刷后」文本对照；
  对照点是 `repl_exec` 的成功/失败。
- 没有做引脚级电气测量（示波器/逻辑分析仪），链路结论基于 REPL 收发与 UART0 占用状态。
- 没有验证断电重启后 UART0 REPL 仍可用（本次均为烧录后自动复位）。
- 按钮用例读到 `false`，因为没有外部按压条件，不作为失败。

## 风险与回滚

- 本次操作会覆盖两台设备上的固件，属可逆操作：把出厂 `uiflow2-{sticks3,stopwatch}-v2.5.3-wifi.bin`
  （artifact `fw-321ef190bde44c5c` / `fw-3ee527ab34b24a56`）按同样流程回刷即可恢复原状。
- NVS 分区偏移在两块板上都未变（都在 `0x9000`，大小 `0x6000`），实验室 Wi-Fi 预置与 `boot_option` 应保持
  不变；本次未回读 NVS 校验，若要严格确认需追加 `read_flash 0x9000`。
- 本次没有修改源码以外的持久系统配置；设备备注变更若需还原，把 `target.notes` 改回原字符串即可。
