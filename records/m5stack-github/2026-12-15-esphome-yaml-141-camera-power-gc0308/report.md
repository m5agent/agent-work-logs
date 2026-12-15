# m5stack/esphome-yaml #141 复核报告

## 1. 背景

- 来源：<https://github.com/m5stack/esphome-yaml/pull/141>（作者 `parker-int64`，head
  `7e786decec9a77869f02bd11b9a5d30c4ab8aa51`，base
  `d31213bd763cfd12e660b9fed2e5445b9152e822`，跨仓 fork `parker-int64/esphome-yaml`）。
- PR 描述：更新 AtomS3R-CAM / AtomS3R-M12 配置、更新 Unit PoE CAM V1.1 配置，并调整
  GC0308 默认分辨率与最大帧率。
- 目标：只读复核改动是否会破坏相机上电顺序、配置组合或固件构建；优先使用本机 Device
  Service 虚拟设备验证运行时行为，无法验证的部分如实标注。

## 2. 改动范围

1. `common/atoms3r-cam-base.yaml` 与 `common/atoms3r-m12-base.yaml`：`on_boot` 从
   priority 700 调用 `id(camera_power).turn_on()` 并延时 200 ms，改为 priority 1001 直接
   调用 `gpio_set_level(GPIO_NUM_18, 0)`、`gpio_set_direction(GPIO_NUM_18, OUTPUT)` 并延时
   1000 ms。注释说明 I2C/SCCB 在 BUS 1000 初始化，因此必须在 1000 之前拉低 GPIO18。
2. `common/cameras/gc0308-controls.yaml`：默认分辨率 640x480 -> 320x240，`cam_max_fps`
   `"5"` -> `"10"`。
3. 删除 `common/.gitignore`、`common/cameras/diagnostics.yaml`、
   `common/cameras/ethernet-diagnostics.yaml`，并从
   `common/unit-poe-cam-w-v1-rev1-base.yaml` 移除 diagnostics package。

## 3. 结论

- **无阻塞性代码缺陷**：配置校验、完整编译、CI target discovery 均通过；生成代码的启动顺序
  符合注释意图；两台可创建的 S3 相机虚拟设备均正常启动并完成相机 SCCB 探测。
- **构建**：`esphome config` 对三个 factory 均通过（两块 Wi-Fi 板仅保留与基线一致的
  provisioning AP 提示）；`esphome compile` 全部成功：
  - AtomS3R-CAM：RAM `159,715 B / 341,760 B`，Flash `1,314,703 B / 3,932,160 B`，
    app `0x141000`，OTA 槽 67% free；
  - AtomS3R-M12：RAM `151,519 B / 341,760 B`，Flash `1,304,755 B / 3,932,160 B`，
    app `0x13e920`，OTA 槽 67% free；
  - Unit PoE CAM V1.1：RAM `39,092 B / 180,736 B`，Flash `569,651 B / 8,126,464 B`，
    app `0x8b1a0`，OTA 槽 93% free。
- **启动顺序**：生成项目排序显示 PR 的 `StartupTrigger(1001)` 先于 `IDFI2CBus(1000)`、
  `GPIOSwitch(800)`、`TemplateSelect/Number(800)` 与 `ESP32Camera(600)`；串口显示
  `Setup esphome.coroutine took 1000ms`（基线为 200 ms），随后 `Setup esp32_camera` 成功。
- **虚拟设备**：`atoms3r-cam`（GC0308，I2C 0x21，`Resolution: 320x240 (QVGA)`，
  `applied GC0308 settings`）与 `atoms3r-m12`（OV3660，I2C 0x3C，`Resolution: 640x480 (VGA)`，
  `applied OV3660 settings at 640x480`）均到达 `setup() finished successfully!`，
  `reset_count=0`。AtomS3R-CAM 78 s 空闲会话输出
  `Received 7 images in last 60s`，无 `Failed to convert frame to JPEG` 错误。
- **非阻塞疑问**：删除 diagnostics 包使 Unit PoE CAM 失去五个 HA 实体与 RTC safe_mode
  storage 设置；需作者确认是否为有意清理。`common/.gitignore` 删除安全，因为根 `.gitignore`
  已覆盖 `.esphome` 与本地凭据文件。
- **需要实机补充的边界**：320x240 下 10 fps 软件 JPEG 的持续吞吐与主循环/API 延迟没有
  实机数据；仓库 `examples/kit/cores3-base-bsp.factory.yaml` 的既有注释记录同平台
  QVGA 软件 JPEG 约 70 ms/帧（约 14 fps 上限），10 fps 约占主循环 70%，需作者或实机确认
  对 BLE/Wi-Fi/API 的并发影响可接受。

## 4. 执行与证据

- 环境：ESPHome `2026.11.3`（本地 venv），ESP-IDF `5.5.6`；本机 Device Service
  esp32sim runtime。
- 实时设备目录检查：`GET /api/v1/devices` 返回的相机相关可创建 profile 为
  `atoms3r-cam`、`atoms3r-m12`、`timercamera`，没有 `unit-poe-cam`。
- 构建：三个 factory 配置的 `esphome config`、`esphome compile` 全部 `rc=0`；artifacts：
  - `atoms3r-cam.factory.bin` `1,380,352 B`，sha256
    `f913aeacf26577c6bb85d726e355074148410a794b3a8ae4385df736bdd7d396`；
  - `atoms3r-m12.factory.bin` `1,370,400 B`，sha256
    `64ac7f7c850a61e8935abcbfd131353f32adef6ac7503e4b7320f5ee20138c15`；
  - `unit-poe-cam-w-v1-rev1.factory.bin` `635,296 B`，sha256
    `bb814cf31886dc4d49b05bdaf96f4a3348b5b2880063ca219ed61d82f654f503`。
- CI：`python .ci/scripts/firmware_ci.py discover --set firmware` 与 `--set examples` 均
  `rc=0`（分别发现 17 与 11 个目标）。
- 虚拟设备：
  - `atoms3r-cam` 35 s 会话（id `8800e6c9c9e34e488e3cf70e60395a3d`）与 78 s 会话
    （id `af8fc7ff8ed74e2984e7883a066d2273`）：启动完成、GC0308 地址 0x21、
    分辨率 320x240、`applied GC0308 settings`；长会话 `Received 7 images in last 60s`；
  - `atoms3r-m12` PR 镜像会话（id `6e3ba6e0827c421690f3c29429278262`）：启动完成、
    OV3660 地址 0x3C、分辨率 640x480、`applied OV3660 settings at 640x480`；
  - upstream main 基线 M12 同日构建并运行（id `a585a983f5944ceaa5110358abd22796`）：
    200 ms 延时，启动和相机探测同样成功，并出现相同数量级的
    `Got invalid frame from camera!` 警告（PR 7 次 vs 基线 6 次，取自相同 30–35 s 窗口），
    说明空帧来自 esp32sim 的 OV3660 JPEG 数据模型限制而非本 PR。
- Unit PoE CAM 配置前后对比：`esphome config` 中移除的实体名为
  `IP Address`、`MAC Address`、`Restart`、`Safe Mode`、`Uptime`；`safe_mode` 文本从 2 处
  变为 0 处，但 SafeModeComponent 仍由默认配置加载。

## 5. 验证分层

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | `PASS` | 三个 factory config/compile 通过；CI target discovery 通过 |
| flash | `PASS`（虚拟设备） | AtomS3R-CAM / AtomS3R-M12 merged 镜像导入并启动到 app |
| transport | `PASS`（虚拟设备） | 串口日志、I2C 0x21/0x3C 探测、SCCB 相机初始化 |
| device_response | `PASS`（虚拟设备） | GC0308/OV3660 传感器识别、分辨率与 cam_apply 日志 |
| data_behavior | `PARTIAL` | GC0308 空闲抓帧 7 images/60s 成功；未走 HA/API 10 fps 推流 |
| visual_or_physical | `NOT RUN` | 无实机；esp32sim 不输出 OV3660 JPEG 帧和真实成像 |
| review | `PASS`（无阻塞项，1 个确认项） | diagnostics 删除行为明确，待作者确认意图 |

## 6. 未覆盖项与风险

- 实机上电轨建立时间、1000 ms 延时收益、GPIO18 驱动毛刺与功耗未测。
- HA/API 推流速率、10 fps 下软件 JPEG 主循环占用、BLE 配网与长稳未测。
- Unit PoE CAM 全新配置后的以太网/相机启动未虚拟验证（缺少 profile）。
- OV3660 图像质量和 JPEG 帧输出未验证（esp32sim 模型限制）。
- diagnostics 实体移除是否影响既有用户 HA 自动化未评估（作者确认意图后可合并）。
- 回滚方式：PR 仅单个提交 `7e786de`，需要时 revert 即可恢复原配置与诊断实体。
