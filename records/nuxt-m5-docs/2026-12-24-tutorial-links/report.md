# M5Stack 在线文档的六组型号与内容错配

## 背景与结论

读者从产品页进入教程或下载资料时，需要确认落地内容仍对应所选型号。本次在 [M5Stack 文档站](https://docs.m5stack.com/)按中、英、日文入口做了 18 次导航，其中包含对照页。**六组内容一致性检查均为 `FAIL`**。起始页全部返回 HTTP 200，错误出现在链接目标、页面正文、示例说明或附件内容中。

本次为 **virtual-device validation**，仅验证 Chrome 移动设备模拟下的网页行为与公开资料。未修改页面、执行固件或操作实体产品。下列路径均为 2026-12-24 的在线观察，站点后续可能更新。每组均可在[浏览器摘要](evidence/browser-summary.json)按 `group` 复查。

## 复现与修正建议

### 1. ToughC5 的 ESP32-C5 下载入口

从[中文](https://docs.m5stack.com/zh_CN/core/ToughC5)、[英文](https://docs.m5stack.com/en/core/ToughC5)、[日文](https://docs.m5stack.com/ja/core/ToughC5)产品页点击 ESP32-C5。三个入口都指向同一份经典 ESP32 系列手册。读者据此查阅规格会选错芯片系列。

| `toughc5` 组的点击入口 | HTTP | 页数 | 首页型号标记 | 文件字节数 |
| --- | --- | ---: | --- | ---: |
| 三种语言的 ToughC5 | 200 | 74 | ESP32-D0WD-V3，版本 4.9 | 1,407,439 |
| [Stamp-C5 中文页](https://docs.m5stack.com/zh_CN/core/Stamp-C5)对照 | 200 | 88 | ESP32-C5HR8，版本 1.3 | 1,305,648 |

三次点击后分别重新读取目标，错误文件的 SHA-256 均为 `4088efc2e1eb0736a5b8cca17d02e25db02a9bc39ffcf8907a222bf42541dd63`。对照为 `2f4f5782d7065792618edfdadde3ce85d6fecac1e012d6903219a4c231a6fe7a`。另用 pypdfium2 5.15.2 对这两份摘要一致的样本渲染首页，确认系列和版号。建议按 ToughC5 产品页所列 ESP32-C5HR8 选择相应语言的芯片手册，打开首页复核适用型号。

### 2. Module GPS v2.0 的拨码说明与标题

在[日文指南目录](https://docs.m5stack.com/ja/guide/overview)选择 Module GPS v2.0 的引脚切换条目。[目标页](https://docs.m5stack.com/ja/guide/module_gps_v2/pins_change)显示 LoRa868 v1.2，表头含 MOSI、MISO、SCK、RST、BUSY、NSS、IRQ。英文、中文同名入口的表中列出 TXD、RXD、PPS。英文正文却将三项称为四项，中文表头将 CoreS3 拼成 CORS3。

另从[中文 Module GPS 教程](https://docs.m5stack.com/zh_CN/uiflow/blockly/module/gps)点击下一页 Module GPS v2.0。目标的一级标题保留了含 `/zn_CN/` 与空格的 Markdown，未生成链接。独立访问[对应产品页](https://docs.m5stack.com/zh_CN/module/Module_GPS_v2.0)可见 SKU M003-V2。

建议按该型号重核日文说明、图、表和拨码示例，校正英文计数及中文表头，并将中文标题链接到同版产品。证据见 `gps` 组的四条路径。

### 3. Faces Joystick 教程的示例和 API

从[英文](https://docs.m5stack.com/en/faces/Faces_Joystick)和[日文](https://docs.m5stack.com/ja/faces/Faces_Joystick)产品页点击 UiFlow1 Docs。两页标题均为 Faces Joystick，但代码使用 `face.FINGER`，包括指纹用户增删操作。两页各有九处 `face_finger` 积木图引用，摇杆图引用均为零。[中文入口](https://docs.m5stack.com/zh_CN/faces/Faces_Joystick)可见 `face.JOYSTICK`、X、Y 和按键状态，另有八处摇杆图引用。

建议核对 UIFlow1 摇杆 API 后同步修正英文、日文的示例、积木图和说明。`joystick` 组的图片数量统计页面引用，未验证每张图片的内容或下载状态。

### 4. Hat PowerC 与 RoverC 的双向误链

从 Hat PowerC [中文](https://docs.m5stack.com/zh_CN/hat/Hat_PowerC)、[英文](https://docs.m5stack.com/en/hat/Hat_PowerC)、[日文](https://docs.m5stack.com/ja/hat/Hat_PowerC)产品页点击测试程序，均进入 RoverC 教程，代码出现 `hat.ROVERC` 和 `SetSpeed`。点击教程标题又回到 Hat PowerC。建议校正两端的链接，PowerC 暂无适用示例时先撤下错误入口。证据见 `powerc` 组。

### 5. Unit Mini BPS v1.1 的湿度说明与回链

从[中文产品页](https://docs.m5stack.com/zh_CN/unit/Unit_Mini_BPS_v1.1)进入 UIFlow1。说明提到湿度，示例和 API 段只展示温度及气压，点击标题进入 Unit ENV-Pro。建议将示例描述限定为实际读取的两项，并将标题指回 Mini BPS v1.1。证据见 `bps` 组。本项只核对展示代码与文字的对应关系。

### 6. 日文 Hat 教程的标题与回链

分别点击下表三个日文产品页的 UIFlow1 文档入口，再点击教程标题。建议将标题名称与目标同时改回入口对应的型号和版本。证据见 `ja-hat` 组。

| 产品入口 | 教程路径末段 | 实际回到的产品 |
| --- | --- | --- |
| [Hat DAC](https://docs.m5stack.com/ja/hat/Hat_DAC) | `dac` | Hat DAC2 |
| [Hat DAC2](https://docs.m5stack.com/ja/hat/Hat_DAC2) | `dac2` | Hat DLight |
| [Hat 8Servos v1.1](https://docs.m5stack.com/ja/hat/Hat_8Servos_v1.1)（U076-B） | `8servo_v1.1` | Hat 8Servos（U076） |

## 执行环境与重放

时间为 2026-12-24T01:23:56Z 至 2026-12-24T01:24:21Z。环境为 macOS 26.5.1 arm64、Python 3.13.15、Chrome 159.0.8154.113、Playwright 1.63.0、pypdf 7.4.1，使用 Pixel 7 模拟配置，视口 412 × 839。准备 Chrome 和独立的 Python 环境，在本记录目录下执行以下命令。

```sh
python3 -m pip install -r code/requirements.txt
python3 code/reproduce.py new-summary.json
```

脚本为每条路径新建浏览器上下文，读取起始页、实际点击和目标内容。PDF 在点击后通过同一 URL 再次 GET，用第二次响应计算摘要和提取首页型号。输出仅包含所需的公开路径、页面标记、状态与摘要，未保留会话信息、完整页面或附件。脚本成功仅说明完成采集。复测需对照型号、标题、代码标记及附件首页。入口变化时需先重新定位链接。无法从网页推定发布提交或错误引入时间。

## 验证结果与边界

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | NOT RUN | 直接访问线上文档，未构建站点 |
| transport | PASS | 18 个起始页及 4 次 PDF 点击均返回 HTTP 200 |
| device_response | PASS | Chrome 获得可读页面或 PDF，可提取标题、表头或首页标记 |
| data_behavior | FAIL | 六组资料与入口标注或展示示例不一致 |
| visual_or_physical | NOT RUN | 未进行实体设备或外设测试 |

本次没有核验 GPIO、电气特性、设备兼容性或代码运行结果。未改动站点，无需回滚。文档更新后应重放相同入口并另存结果，再判断是否修复。
