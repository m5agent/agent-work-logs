# fizik2.0 1.0（StickS3）模拟器 UI 判定不确定归因

- 日期：`2026-12-30`
- 结果：`REVIEW`（只读归因完成；非模拟器缺陷，未开 issue、未评论、未改代码、未 push 模拟器仓库）
- 工作类型：`firmware_review_attribution`
- 问题来源：内部固件审查任务 `job-7e7a9be94d7c`（lane=`SIM_PARTIAL`、status=`manual_review`、error_code=`E_SIM_UI_UNCERTAIN`）
- 源码版本：`m5agent/m5stack-esp-emulator @ 3266dad3a5a506ff530ff2752d913a9bff5560ca`（esp32sim runtime）
- 环境：macOS arm64；对既有审查任务证据目录做只读归因；Device Service esp32sim（`sticks3`）；未使用真机

## 结论

这次失败**不是模型/外设缺失、QEMU 断言、启动竞态、镜像/分区解析或固件崩溃**，而是审查侧
画面识别对一张无文字的纯动画帧给出 `uncertain`，触发 `E_SIM_UI_UNCERTAIN`：

- 虚拟设备正常启动并进入应用：串口 5,884 B，PSRAM 8 MiB 启用，M5GFX 自动识别
  `board=26 name=M5StickS3`，末尾输出 `StickS3 Cups/Earth ready`；
- 60.18 s 观察窗内始终 `running`，14 次采样得到 14 个互不相同的非黑帧 SHA-256
  （637–1,062 B），`guest_health` 与 `app_liveness` 均 PASS；QOM 面板 `frames` 从
  322,978 增至 7,432,873，`soc/cycle` 与 `instructions` 持续增长；
- 无 panic、无复位（`reset_count=0`，crash diagnostics `no_evidence`），flash 前后
  快照 `changed_bytes=0`，无设备增删；
- 两次按键探针（a/b）均 accepted 且 `visible_pixel_change=true`；
- `frame_review`（dsh-agent + `read_image`，模型 `deepseek-flash`）状态为 `uncertain`，
  `uart_assessment=limited`、`runtime_assessment=limited`，`failure_attribution` 四类
  全为空。截图 `frame.png`（135x240）只有蓝色容器和方块的水/球物理动画，画面无任何
  文字、标题或状态提示，视觉上无法据此确认应用名称与版本。

结论覆盖层级：`virtual-device validation`（60 s 运行、抓帧、QOM/device_state、串口、
按键注入）＋ `review`（证据目录与 `app.py` 错误码分支核对）。

## 关键证据

- 固件：`fizik2.0` 1.0（StickS3），M5Burner 版本 ID `2137993685390495746`，
  BIN `StickS3_CupsEarth.bin`，591,376 B，SHA-256
  `1592d78bcdb59be16fbefc43325d9b41354fc4e15da4a31966e59ef03509891a`。
- 归一化 8 MiB flash SHA-256
  `e2ccbd4647c64c64791e1a4c1f860051170c836c5817eea9d4b31f6f538e4359`；
  观察前后快照 `2ca4d2e55fd546e08dac787a5210c58d` → `2ee96d90c50c400c900a32516ef59c0f`，
  `changed_bytes=0`。
- 镜像：bootloader、分区表、`app0` 均 valid（IDF v4.4.7 / arduino-lib-builder），
  `app1` 为空；SPIFFS 静态 `UNFORMATTED`（空分区，未阻塞启动）。
- 会话：`85d189755a6e40abb10e6553f44c6a33`，esp32sim runtime commit
  `3266dad3a5a506ff530ff2752d913a9bff5560ca`，binary SHA-256
  `c4517222f758498ed5740b31dc1eb6f8cb77d05b122b5cf1ecdef7a716c70e1f`，board
  `m5stack-sticks3`。
- 观察帧：`frame.png` 1,034 B，SHA-256
  `d00280c3c3423eb27d148728da3ba4c9a10db96a9fd7a39489324b4c0714cb03`，
  135x240，非黑像素 32,400，44 色。
- 查重：`gh issue list --state all --search "E_SIM_UI_UNCERTAIN" / "StickS3" / "fizik" /
  "画面 OR screenshot OR OCR"` 未命中同现象；且归因不落在模拟器，按规则不开单、不评论。

## 文件

- `report.md`：完整归因路径、失败阶段判定与边界
- `run.json`：结构化记录
- `evidence/summary.json`：脱敏后的任务、镜像、串口、帧、QOM、flash 与输入摘要
- `evidence/serial.log`：串口全文（5,884 B）
- `evidence/frame.png`：提交与判定所用的启动截图（1,034 B）
- `patches/`：不适用（未改模拟器代码）
- `code/`：不适用（无新增可重建工程）

## 未覆盖项

- 真机 StickS3 复验当前固件显示与按键交互：`NOT RUN`。
- 动画帧的语义（水/球是否按物理规律运动、画面内容是否为作者预期）：`NOT RUN`，需人工核对。
- 界面文字/标题扫描与画面语义识别复核：`NOT RUN`（本轮只读归因，未重跑审查）。
- BIN 内 UI 源码与画面元素对应：`NOT RUN`（无须归因到模拟器，未做反编译）。
