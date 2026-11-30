# esp32sim 上的 StickADV、Tab5 与 Star Touchpad

日期为 2026-11-30（UTC+08:00）。以下应用结果均为原生 Device Service 上的 **virtual-device validation**。固件症状和验收分别来自 [#278](https://github.com/m5agent/m5stack-esp-emulator/issues/278)、[#226](https://github.com/m5agent/m5stack-esp-emulator/issues/226)、[#293](https://github.com/m5agent/m5stack-esp-emulator/issues/293)。

## 执行身份

| 项目 | 标识 |
| --- | --- |
| esp32sim 基线 | `c725503807a458cb817bfe980c787e9f6b15fa3d` |
| P4 AES/AXI GDMA 提交 | `53033e0adcb3b8bb89e7b76f6485310f2caa5670` |
| S3 RWIP 启动与 S3 USB FS 提交 | `3f206147ee6192f8bfd94fc15a60b4dde5cd8861` |
| S3 RWIP 软件唤醒与时隙中断提交 | `841274a0a78327b6165759decb61d32b5dce2412` |
| Device Service 源码 | `07171370aeaf49c2e96bf12b666a7a626830cf13` |
| 候选分支 | [`m5/fix-issue-usb-ble`](https://github.com/m5agent/esp32sim/tree/m5/fix-issue-usb-ble) |
| 原生 S3 ROM ELF SHA-256 | `c0ce0f338d1de1bdc6efbef1591779a2a42c1ab7d759d3c6ae8ae63a7dd34cfd` |
| 原生 P4 ROM ELF SHA-256 | `948f2c7d108d04a9c3a982f9c1c498fb17f2c4a68abc51f87782592034d7ce44` |

固件文件和 Flash 规范化后的 SHA-256 分别如下。运行时二进制、串口、帧与 ZIP 摘要见[证据目录](evidence/)。

| 固件 | 原始 SHA-256 | 规范化 Flash SHA-256 |
| --- | --- | --- |
| StickADV .2 app-only | `f3bdfd50fc651560c433fc606b34c7aa0b144b3fa80c33f753a56a06eec4a351` | `b4dafc169a6a9b2cd656791a67aa69b0d40e1ad3563fa40b35700f3896fe574d` |
| StickADV .2 merged | `d50916a5cb3edac0be6dd4eac965856179de90c35fa4c4988bf17c9fa9eca105` | `1ed2344e7bd749ebe0af1a1a22c62396054fff151a4f9970fcf253146c1e09c3` |
| Maker Fighter 1.4 | `d96962362b262bcc4e5abcf6a720a2de1a53f0869c87916fd3f798eb845e08b6` | `4da826b590d879ccb7728b20257c1847a8093868eb2752600994f1242438bdeb` |
| M5TabOS 0.9.1 | `08aa10d0caeaf7835cd2f93ee66a8d2042ce15bd6e52350df6b96c70ec8bbe3e` | `8def8f22155f9b7459c75de9aea02f6401ccc5f65341fcf52a5e6992b9c875ec` |
| Star Touchpad 0.9.10 | `23b62091f0eb8ebc6dd6604284310fb69b2fb11d5a5238e2c14b0d504eb0a036` | `921b12b686d99c1eaed44047be4e287e9c49a865d5a94fec2f54d7ec511645e9` |

## #278 Cardputer-ADV StickADV .2

### Flash 拼装和阻塞定位

两条路径都使用 8 MiB Flash、`0xff` 擦除填充、`0x0` 的 bootloader、`0x8000` 的分区表及 `0x10000` 的第一应用分区。

| 路径 | 应用与数据分区 |
| --- | --- |
| app-only 原始应用叠入板型启动上下文 | NVS `0x9000/0x6000`，PHY `0xf000/0x1000`，factory `0x10000/0x541000`，sys `0x551000/0x100000`，vfs `0x651000/0x1ae000`，无 coredump |
| 厂商 merged | NVS `0x9000/0x5000`，otadata `0xe000/0x2000`，OTA0 `0x10000/0x330000`，OTA1 `0x340000/0x330000`，SPIFFS `0x670000/0x180000`，coredump `0x7f0000/0x10000` |

比较 app-only 原始文件和最终拼装中 `0x10000` 起的应用范围，字节完全一致。两个分区表扇区的 SHA-256 分别为 `1a1ac60b5fcc93443cd099040766eef37f79a2def1e0c5f96d4ad12aea630fd7` 和 `f4e3b6cfe370c81dca210d57f3c463f924a539842a19fff6eda4615278ee97a2`。

使用厂商 merged 的 bootloader 与分区表，再叠入同一 app-only 字节的对照也重现黑帧。基线诊断中两种固件都访问 DWC2 的 `0x60080040`，返回 Core ID `0x4f54400a`。基线停止位置在 ROM 的 `r_rwip_time_get`，反复等待 `0x6003101c` 的采样忙位清除。只修正 DWC2 FS 选择的对照仍停在这里。加入 RWIP 时钟采样后，旧版初始化进一步出现 `lld.c` 的控制器版本校验。候选通过 RWIP 的半槽时钟、版本寄存器和软复位语义完成这些步骤。

### 应用结果

`PASS`。候选的 app-only 与厂商 merged 都显示 240×135 的 STICKADV 标题界面和 `PRESS [OK] TO FLY` 按键提示。各自最后一帧有 28,748 个非黑像素，分别为 221 色和 226 色。板型采集到 SPI RAMWR、像素写入和打开的背光。叠加 service control patch 后，两种拼装的末帧也都有 28,748 个非黑像素，分别为 222 色和 213 色。app-only 仍可报告缺少 coredump，随后继续输出实际界面。S3 DWC2 的 FS 模式选择与帧周期有定向寄存器测试，StickADV 启动路径未挂载外接 USB 设备，S3 host 端点传输仍为 `NOT RUN`。同提交的独立回归用官方 UIFlow2 v2.5.5 在 Cardputer-ADV 得到 31,246 个非黑像素，TCA8418 读到 Enter、Space、Del 的六个按下和释放事件。StickS3 同版 stock 固件经 S3 DWC2 device 路径完成 FS 枚举、CDC-ACM 数据传输及 REPL 回显 `7303`。

## #226 Tab5

### Maker Fighter 1.4

`PASS`。在 GT911 Tab5 上用同一原始固件启动。通过 Device Service 用 `usb-hid` 挂载虚拟 gamepad，再注入三字节的按下、释放、摇杆及另一按键报告。基线使用此顺序完成设备、配置和 37 字节 HID 报告描述符，地址由 0 切换到 1，配置完成后回读 6 个 EP1 interrupt-IN 报告。应用串口输出 `usb: joystick connected`。第 18 秒仍显示 `TOUCH TO START`，第 24 秒显示 `ARCADE / TAG BATTLE / TRAINING / SETTING`，第 36 秒进入 `PLAYER SELECT`。独立的只挂载对照停留在标题。候选提交在识别到 joystick connected 后发送同样的报告，收到 6 个 EP1 interrupt-IN，于第 75 秒显示菜单、第 90 秒进入选人页。叠加 service control patch 的复跑同样收到 6 个 interrupt-IN 报告，在第 64 秒的帧中看到菜单，第 80 秒出现选人页。P4 枚举使用现有 HCD 路径。

### M5TabOS 0.9.1

`PASS`。先用 ST7123 显示变体复现，再复测默认 GT911 板型。补丁前进到 `app_main` 与 Wi-Fi 初始化，CPU0 在 `0x402422ca` 反复检查 AES 状态寄存器 `0x5009004c`，等待 DMA DONE。当时的 SDMMC 命令和 DSI 扫描计数均为零。

P4 通过 AXI GDMA trigger 4 从 OUT 描述符读取数据，由共享 AES 引擎处理，再通过 IN 描述符写回数据和 EOF。写回成功后状态进入 DONE。定向 MMIO 测试验证 AES-128 标准向量、描述符结果和 IRQ。

候选会话越过等待点。串口记录了 Wi-Fi 密码密钥创建、应用注册、USB-A 主机初始化和 `M5tabOS 0.9.1 iniciado - boot concluido`。同次会话的 DSI 帧显示 `Bem-vindo ao M5tabOS`，末帧 720×1280，非黑 232,553 像素，343 色。叠加 service control patch 的复跑同样得到 232,553 个非黑像素的欢迎页，并记录 596 次 DSI 扫描。默认 GT911 板型复跑同样返回 `app_main`、记录 173 次 DSI 扫描，证据包内的末帧出现同一个欢迎页。两个中间会话曾以 code 1 提前退出，具体原因未定位。最终提交的 GT911 和 ST7123 会话最迟在第 40 秒采到欢迎页。第 128 秒，两者仍显示该页，各有 232,553 个非黑像素。GT911 会话后续末帧全黑，控制器同期记录 DSI sleep=true 和背光 PWM 为零。联网、应用安装及 ST7121 触屏变体为 `NOT RUN`。

## #293 StopWatch Star Touchpad 0.9.10

### 阻塞与控制器路径

基线到达 `BLE_INIT` 后卡在 `r_rwip_time_get` 的 `0x6003101c`。实现时钟采样后的中间构建进一步触发 `assert lld.c 324, param 00000000 09001b00`。版本和复位语义通过后，同一固件在 `0x4207cf33/35` 轮询 `0x60042000` 的 bit 15。提交 `3f206147` 实现 bit 31 请求和 bit 15 确认后通过该轮询。随后固件写 bit 4 请求唤醒，将 RWBLE 源 8 映射到 CPU0 的 IRQ 23。此时宿主接受触点和拖动，20 个采样帧仍全黑。

仅加 IRQ 的独立诊断反复进入 `r_btdm_isr`。ISR 使用 `0x600312d8` 的聚合状态，当时直接 RWIP 状态为 `0x8`，聚合寄存器没有待处理事件。另一次诊断保留固件配置的聚合使能跨 link reset，首次唤醒进入 PHY 初始化。时隙纠正请求在第一次完成后还保持置位，第二次写入未产生新事件。

最终补丁通过 S3 中断矩阵交付软件唤醒事件，支持 raw、mask、W1C 和聚合状态。返唤时钟纠正通过模拟时钟在下一个半槽产生事件并清除 bit 3，允许后续再次触发。定向测试覆盖两轮请求、屏蔽和清除、聚合配置跨 link reset、半槽定时以及 CPU IRQ 23。 [ESP-IDF S3 中断源](https://github.com/espressif/esp-idf/blob/v5.4.3/components/soc/esp32s3/include/soc/interrupts.h)

### 应用结果

`PASS`。使用同一个 16 MiB 规范化 Flash，服务会话输出原应用的 `BMI270 accelerometer ready` 和 `CO5300 468x466; CST820`。第 6 秒的 466×466 帧已有 19,987 个非黑像素。主页显示 `Touchpad`、`Start` 以及初始灵敏度 `1.0x`。点按 `+` 后同会话显示 `1.5x`。点按 `Start` 后进入触控板视图，随后接受拖动。同会话跟踪记录了 9,749 次对地址 `0x15` 的 CST820 读事务。虚拟 central 配对和 HID 数据面为 `NOT RUN`。

## 复现

从已注明的 fork 提交构建原生 `esp32sim` 和 `esp32sim-p4`，使用同一 ROM ELF、上述 Device Service 源码及隔离状态目录。候选的原生构建是 `CARGO_PROFILE_RELEASE_LTO=false CARGO_PROFILE_RELEASE_CODEGEN_UNITS=8 cargo build --release -p esp32sim --bin esp32sim --bin esp32sim-p4`。首次试用的单独覆盖链接参数未能链接带 LTO 的依赖，将配置统一用于所有 crate 后完成构建。用带 service control patch 的可执行文件复测时，补丁 SHA-256 为 `6d6505940cc803761629b0e595062fa087ff02b9d01e5bcdf94c1561672bd0a8`。证据摘要分别记录执行阶段和实际二进制 SHA-256。

1. 校验上表原始固件。app-only 先按分区表拼到 8 MiB Flash，否则服务会在结构校验处拒绝原始 app。使用规范化后的 app-only 与其余原版固件上传，调用 `POST /api/v1/firmware/import`。检查返回的规范化 Flash SHA-256。创建 `runtime=esp32sim` 会话，按上表选对应设备，M5TabOS 带上 `runtime_variant=st7123`。
2. 用同一会话调用 `/input` 和 `/frame.png?max_age_ms=0`。Maker Fighter 首次挂载后等待 `joystick connected`，依次发送 `[0,0,1]`、`[0,0,0]`、`[127,0,0]`、`[0,0,0]`、`[0,0,2]`、`[0,0,0]`。Star Touchpad 点按 `(325,325)` 的灵敏度按钮、点按 `(233,248)` 的 Start，再从 `(130,210)` 拖到 `(315,250)`。StickADV 与 M5TabOS 的 UI 验收依赖正常上电启动。
3. 从同一会话下载 evidence ZIP，核对 runtime identity、串口、控制器和 PNG。随后 `DELETE /api/v1/sessions/{id}?purge=0&retain_flash=0` 并检查 stopped 和临时 Flash 释放。记录建立在独立服务测试上；撤回候选变更只需继续运行当前已部署的 fork 版本。

## 回归与发布

证据只保留固件与运行时哈希、控制器计数、精选串口标记、输入与帧摘要。连接标识、端点、完整日志和会话包均留在运行端。

最终提交的 workspace release 通过 1,969 项，默认忽略 117 项。定向原生 BLE 样本通过 10 项，Node/WASM 的 C3 广播与连接/断开样本均通过。CoreS3 Arduino 为 15/15，ADV Arduino 为 11/11，使用固件归档的重建样本。StopWatch Arduino 为 17 个 PASS 和 1 个文档缺陷。另用可获取的官方 UIFlow2 v2.5.5 通过主页、输入变化和 USB REPL 三条 stock 检查。历史 stock 镜像与这个替代版本的哈希均在证据中列明。

专门的 guest 回归与原版应用结论分别记录在 [regression.json](evidence/regression.json) 和[会话证据](evidence/)。Tab5 原版 UIFlow2 v2.5.3 和 v2.5.4 主固件均已按原记录核对哈希。原 stock 矩阵用的 C6 2.12.6 映像及原 SDK MSC 探针未恢复。两份原版 P4 固件均使用相同的 C6 2.0.13 复跑。用 Arduino ESP32 3.3.13 重建的 SDK MSC 探针在基线与候选均只完成相同的 8 笔 EP0 事务。切换到原记录的 M5Stack Arduino 3.2.5 重建探针后，两条路径均完成枚举、READ(10) 和扇区 4 校验，控制器记录了 BOT 命令、512 字节数据和状态。恢复后的 Tab5 回归为 25 个 PASS、1 个已知文档缺陷，另有 2 个上游无对应例程的 NOT RUN。原 Maker Fighter 检查的三个子会话先后触发 150 秒宿主超时，延长宿主限时后按同一输入全部完成。已推送验证过的 fork 候选，待协调方合入。#278、#226 和 #293 均达到各自的应用验收条件。浏览器内的原版应用和实机验证为 `NOT RUN`。
