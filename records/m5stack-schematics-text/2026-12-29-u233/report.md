# 四路电机驱动与继电器模块的控制器型号

## 产品与工程

用 Chrome 打开中英日三种语言的单路驱动、四路驱动、4Relay v1.1 页面并回读正文。用 Linux 访客读取相同源文件比对摘要。将两张原理图 PDF 每页提取文字、拼接并忽略空白后核对 U1。详见[文件摘要及核对值](evidence/models.json)。

- [U233 工程](https://github.com/m5stack/M5Unit-EncoderMotor-Driver-Internal-FW/tree/57ce3a8f97c615a381acd9b7796f60a9ff539a57/Unit-4EncoderMotor-Driver/code)中 APP 和 IAP 的 ioc 均以 STM32F030C8T6 为目标。U232 对应 STM32G031G8U6。U233 的 APP/Core/Inc/main.h 给出的默认值为 0x24，范围 0x08 到 0x77。图上没有标明总线地址。核对项目、存储布局和应用说明，提到升级及分区，仍缺不同板次适用的用户工具与支持说明。未刷写设备。
- [4Relay 工程](https://github.com/m5stack/M5Module-4Relay-Internal-FW/blob/8bdad17b02ae3867f614ad85015f11007059c488/MDK-ARM/RelayX4.uvprojx)指向 STM32F030F4Px，原理图和规格表为 STM32F030F4P6。修订后三语特性和规格一致。

## 图纸复查

以相同图像摘要和新版产品页生成事实清单。第一版沿用地址待核状态却没有对应问题，发布校验按预期失败。改为明确记录图中未标地址，另列固件依据。重跑两遍发布脚本，第二遍[未改动输出](evidence/publish.json)。保留两项电源和额定条件的疑问。以两版文档分别写入临时表，逐行提取原理图摘录，要求同一行包含整组词。[复测](evidence/replay.json)仅反映局部检索证据，未测在线排序。

该分支通过 22 项测试。本地与另 20 项修订试合后有清单和两份表格冲突。按合入前的清单添加 U233 并重新导出。550 个唯一产品，两种表格含表头共 551 行内容一致，再跑 22 项测试通过。未合入上游。
