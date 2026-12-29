# fizik2.0 1.0（StickS3）模拟器 UI 判定不确定归因报告

## 背景

固件审查任务 `job-7e7a9be94d7c`（StickS3，lane=`SIM_PARTIAL`，status=`manual_review`，
error_code=`E_SIM_UI_UNCERTAIN`）结论为“画面内容无法确认，请人工核对截图。”，已提交
Burner（`afterStatus=PENDING`）。目标是判断本次失败是否落在模拟器侧，只有能归因到
模拟器缺陷时才提交 issue。

## 失败阶段定位

1. **镜像与分区解析**：8 MiB 归一化镜像（固件 hash `cd320dbf…`）bootloader、分区表、
   `app0`（IDF v4.4.7 / arduino-lib-builder）均 valid；`app1` 为空；分区表止于 8 MiB。
   串口 ROM 正常加载并进入应用。SPIFFS 静态为 `UNFORMATTED`（空分区），未阻塞启动。
   排除镜像解析/分区失败。
2. **模型/外设缺失与 QEMU 断言**：runtime 为 esp32sim，串口识别 PSRAM 8 MiB 启用，
   M5GFX 自动识别 `board=26 name=M5StickS3`，I2C 初始化后仅有预期的 `ack wait` 调试日志；
   无 host 断言、illegal instruction 或外设缺失导致的启动停滞。
3. **固件崩溃与启动竞态**：`reset_count=0`，crash diagnostics `status=no_evidence`，
   panic 计数 0、重启请求 0、无 core dump；串口末尾输出 `StickS3 Cups/Earth ready`。
   device_state 的 guest_progress 为 `retired_instructions` 且持续增长。
4. **运行与界面响应**：`boot_and_ui` status=`PASS`、`ready=true`（`frame_nonblank`），
   60.18 s 内 14 次采样全部 `running`，14 个帧 SHA-256 互不相同（637–1,062 B 非黑帧），
   QOM `panel.frames` 322,978 → 7,432,873、`soc/cycle` 与 `instructions` 持续增长，
   `guest_health` 与 `app_liveness` 均 PASS；flash diff `changed_bytes=0`，无设备增删。
   按键 a/b 注入均 accepted 且 `visible_pixel_change=true`。
5. **根因**：`failure_attribution` 四类（emulator_or_transport / firmware / unknown /
   evidence_collection）全为空。`frame_review`（dsh-agent + `read_image`，模型
   `deepseek-flash`）对启动截图返回 `state=uncertain`，`uart_assessment=limited`、
   `runtime_assessment=limited`；审查服务 `app.py` 在该状态不在 `application/title/setup`
   时返回 `E_SIM_UI_UNCERTAIN`。截图 135x240 仅含蓝色容器与方块的水/球动画，无文字、
   标题或状态提示，视觉模型无法据此确认应用名称/版本，属于审查侧画面识别不确定，而非
   模拟器缺陷。

## 证据摘要

- 固件身份：`StickS3_CupsEarth.bin`，591,376 B，SHA-256
  `1592d78bcdb59be16fbefc43325d9b41354fc4e15da4a31966e59ef03509891a`；M5Burner 版本 ID
  `2137993685390495746`。
- 运行环境：esp32sim runtime commit
  `3266dad3a5a506ff530ff2752d913a9bff5560ca`，binary SHA-256
  `c4517222f758498ed5740b31dc1eb6f8cb77d05b122b5cf1ecdef7a716c70e1f`，ROM SHA-256
  `c0ce0f338d1de1bdc6efbef1591779a2a42c1ab7d759d3c6ae8ae63a7dd34cfd`，board
  `m5stack-sticks3`，8 MiB flash / 8 MiB PSRAM。
- 串口全文 5,884 B（SHA-256 `d2872807…`），末尾 `StickS3 Cups/Earth ready`。
- 观察窗：60.18 s，14 次采样，final state `running`；帧大小 637–1,062 B，哈希全不相同。
- QOM diff：`panel.frames`、`panel.version`、`soc/cycle`、`instructions`、`interrupts`、
  `exceptions` 变化，无设备增删。
- 启动截图 `frame.png` 1,034 B，SHA-256 `d00280c3…`，135x240，非黑像素 32,400，44 色。
- flash diff：`changed_bytes=0`（8 MiB 前后内容一致）。

## 查重与处置

在 `m5agent/m5stack-esp-emulator` 以 `E_SIM_UI_UNCERTAIN`、`StickS3`、`fizik`、
`画面 OR screenshot OR OCR` 搜索，未命中同现象 issue。归因落在审查侧画面识别分支，不满足
模拟器缺陷开单条件：未创建 issue、未补评论、未修改模拟器代码、未 push、未关闭 issue。

## 未覆盖与风险

- 未在真实 StickS3 上复跑当前固件，实机显示与按键交互未验证。
- 截图仅为无文字的物理动画，画面语义是否符合作者声明（水体与球体物理效果）需人工核对。
- 未重跑审查服务或调整视觉判定，也未反编译 BIN 核对界面实现。
- 未修改模拟器模型、未做回归。
