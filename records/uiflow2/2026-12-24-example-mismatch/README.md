# UIFlow2 示例的主题与控制器错配

- 日期　2026-12-24
- 结果　`PARTIAL`，已复现，未修复
- 工作类型　`report`
- 问题来源　[UIFlow2 示例目录](https://github.com/m5stack/uiflow-micropython/tree/2f4768698a5981dba838f44f300ba07f620c3da2/examples)
- 源码版本　`m5stack/uiflow-micropython@2f4768698a5981dba838f44f300ba07f620c3da2`
- 环境　UIFlow 2.0 V2.5.6 编辑器，UIFlow2 v2.5.5 固件，esp32sim 虚拟 CoreS3、Core2 与 Dial

## 结论

Arc 示例显示开关，Window 的积木工程显示 CoreS3 温度条，AirQ 的 SCD40 Python 文件与 Dial 旋钮示例完全相同。另有七个积木工程的文件名与实际加载的控制器不一致。

## 关键证据

- 运行方式为 virtual-device validation。使用官方固件和独立虚拟会话，固件原件及运行镜像均记录摘要。
- 虚拟 CoreS3 上的 Arc 示例收到两次触控，串口依次输出 `switch0 checked` 和 `switch0 unchecked`。
- [运行摘要](evidence/executions-summary.json)包含帧图摘要、固件及运行环境。[工程核对](evidence/projects-summary.json)记录 UIFlow2 编辑器观察，另有[虚拟设备逐件回读](evidence/project-serial-summary.txt)。

## 文件

- [完整报告](report.md)与[结构化记录](run.json)
- [工程元数据读取脚本](code/main.py)
- 未改动上游，补丁不适用。

## 未覆盖项

未在实物上运行。未测 AirQ 的传感器、无线通信、测距及全部控件的交互。控制器字段与文件名不符不能单独证明程序在另一设备上不能运行。
