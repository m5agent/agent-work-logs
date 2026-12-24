# UIFlow2 示例和实际加载内容的对照

## 背景与结论

对照[公开来源](https://github.com/m5stack/uiflow-micropython/tree/2f4768698a5981dba838f44f300ba07f620c3da2)里的文档、Python 示例和积木工程，复现读者照文档打开、运行后看到的内容。结果为 `PARTIAL`。确认四个示例文件与其他主题的文件逐字节相同，另外七个工程的机型名称与控制器字段不符。未定位这些差异产生的编辑或导出步骤。

## 执行环境与复现

1. 在上述固定版本检出 `examples/` 和 `docs/source/`。用 `shasum -a 256` 核对[清单](evidence/projects-summary.json)中的文件。两文件是否相同也可用 `cmp` 验证。
2. 按对应的 `docs/source/refs/*.ref` 链接打开 UIFlow 2.0 V2.5.6 临时工程，查看 Project Name、Controller 与 Python 页。原链接跟随 develop 分支。复测遇到分支变更时，可把链接里的分支替换为固定提交，再核对文件摘要。本轮未连接实物、保存云端项目或下发设备。
3. 使用[模拟器平台](https://github.com/m5agent/m5stack-esp-emulator/tree/81617926b34cd0f931d83762d00c9de66ef641cd)，运行时 esp32sim `3266dad3a5a506ff530ff2752d913a9bff5560ca`，UIFlow2 v2.5.5，模式 `uiflow-live`。每次新建对应型号的会话，通过 UART REPL 提交原文件，核对同一次执行前后的程序身份，读取串口及帧缓冲。固件摘要、运行镜像摘要、会话时间和各次观察见[运行记录](evidence/executions-summary.json)。
4. 将清单中 `projects` 的十个工程按原文件名放入同一目录，加入 [main.py](code/main.py)，作为完整文件包在虚拟 CoreS3 运行。十条 `M5F2` 输出的文件名、字节摘要和 `type` 均与来源相符，最后打印 `M5F2_END`。[串口摘录](evidence/project-serial-summary.txt)只保留这十一行。此步骤仅从虚拟设备读取项目数据，编辑器实际加载结果另行核对。

## 复现结果

### Arc 与 Window

[Arc 文档第 16–39 行](https://github.com/m5stack/uiflow-micropython/blob/2f4768698a5981dba838f44f300ba07f620c3da2/docs/source/m5ui/arc.rst#L16-L39)指向的 Python 和积木工程分别与 Switch 目录下同后缀示例相同。编辑器加载得到 `M5Switch`。在虚拟 CoreS3 直接运行 `examples/m5ui/arc/cores3_arc_event_example.py`，等待两秒。两次触控 (158, 106)，每次保持 0.45 秒，得到如下三帧。串口按次输出 `switch0 checked` 和 `switch0 unchecked`。

| 初始 | 首次触控 | 再次触控 |
|---|---|---|
| ![灰色开关](evidence/arc-replay-0.png) | ![绿色开关](evidence/arc-replay-1.png) | ![再次关闭](evidence/arc-replay-2.png) |

[Window 文档第 38–60 行](https://github.com/m5stack/uiflow-micropython/blob/2f4768698a5981dba838f44f300ba07f620c3da2/docs/source/m5ui/win.rst#L38-L60)指向的 `window_core2_example.m5f2` 与 `m5ui/bar/cores3_temperature_meter_example.m5f2` 相同。编辑器显示 CoreS3、ENV Pro 和 M5Bar。对照运行同名 Core2 Python 示例，首轮两秒处仅见黑帧，独立重跑等待八秒后出现窗口。未确认左右按键回调。

![Core2 的 Python 对照窗口](evidence/win-long-0.png)

### AirQ SCD40 与 Dial

[SCD40 文档第 18–36 行](https://github.com/m5stack/uiflow-micropython/blob/2f4768698a5981dba838f44f300ba07f620c3da2/docs/source/hardware/scd40.rst#L18-L36)指向的积木工程在编辑器显示 Air Quality，生成代码引用 SCD40。Python 示例 `hardware/scd40/airq_scd40_example.py` 与 `hardware/rotary/dial_rotary_example.py` 相同。可用虚拟设备中没有 AirQ，选择两文件共同指向的 Dial 旋钮路径。运行原文件在第 30 行 `Rotary()` 得到 `NameError: name 'Rotary' isn't defined`。

另开会话，仅将第 8 行改为 `from hardware import Rotary`，画面显示数字 0。注入 `delta=3` 后采样显示 -2，随后第二次输入返回 `input_busy`。可确认进入旋钮显示路径，未验证旋转方向和完整步数。显式导入仅是 Dial 对照，无法补齐 SCD40 例程。

| 显式导入后 | 第一次输入后采样 |
|---|---|
| ![初始读数](evidence/rotary-import-0.png) | ![旋钮读数发生变化](evidence/rotary-import-1.png) |

### 七个工程的控制器

UIFlow2 编辑器实际显示与虚拟 CoreS3 从原件读取的 `type` 一一对应。以下均为 `examples/` 相对路径。

| 文件 | 编辑器显示 | type |
|---|---|---|
| `iot-devices/switchc6/cores3_switchc6_example.m5f2` | Core2 | core2 |
| `m5ui/buttonmatrix/cores3_buttonmatrix_basic_example.m5f2` | Core2 | core2 |
| `m5ui/roller/cores3_roller_basic_example.m5f2` | Core2 | core2 |
| `unit/adc/adc_cores3_example.m5f2` | Core (Basic/M5GO/Gray) | basic |
| `system/m5ble/m5ble_client_cores3_example.m5f2` | Core (Basic/M5GO/Gray) | basic |
| `unit/uwb/core2_uwb_anchor_example.m5f2` | StickC-Plus2 | stickc-plus2 |
| `unit/uwb/stickc_plus2_uwb_tag_example.m5f2` | Core2 | core2 |

## 验证结果与边界

| 层级 | 状态 | 依据 |
|---|---|---|
| build、flash | NOT RUN | 使用已有固件，无实物烧录 |
| transport | PASS | 虚拟设备程序提交、串口、帧缓冲可用 |
| device_response | PASS | 工程摘要及类型逐一读回，CoreS3 收到触控 |
| data_behavior | FAIL | 示例主题与文件内容、文件名与控制器有上述差异 |
| visual_or_physical | PARTIAL | 已复现开关和窗口，未覆盖实物及全部交互 |

首次使用预览辅助工具读取设备状态和触控分别遇到 409 和 400，后改用独立会话的帧和输入接口。单独会话首轮请求缺少初始执行参数，已设为 `expected_execution_id=null` 重跑。上述服务请求失败未计入示例故障。记录为 virtual-device validation，未判定实机 I/O、无线及传感器性能。没有在虚拟设备执行全部积木导出的业务程序。

## 风险与回滚

误用样例可能选错控制器、控件或外围设备。建议逐项核实目标板、端口及例程用途，重新导出并对照两种示例。未修改上游，无需回滚。运行证据仅保留筛选后的字段、经核对的帧图和文件摘要。省略服务地址、设备标识及启动串口，临时会话和执行编号以 SHA-256 表示。完整采集包保留摘要和字节数。
