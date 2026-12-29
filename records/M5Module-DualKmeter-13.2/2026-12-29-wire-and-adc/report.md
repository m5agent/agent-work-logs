# Dual Kmeter 总线配置与电源寄存器核对

## I²C 配置与读取

按[源码、环境和固件摘要](evidence/clock.json)在虚拟 StickS3 运行[同一探针](evidence/WireProbe.ino)。新开总线默认请求 100000，旧版本回读 160，取消 8 位中转后为 100000。已开启的 400000 总线维持原值。空总线调用 setClock 返回 false 而速率缓存已更新。读回的是 Wire 配置，未测时钟波形。

[双模块示例](evidence/pair.json)与内部固件 1ad6c1233f1b69922acad13c5d7f4c79870530ff 对照 16 个地址。用两个对象检查 0x11、0x12、独立选择的通道、正负读数和未应答分支。Basic 无附件首次默认调度出现 watchdog。保持镜像，使用单线程 TCG、icount 自动步长、关闭对齐和启用 sleep 后两版均报告两个地址无应答。未测温度及真实接线。

## 电源与文档

[驱动记录](evidence/driver.json)包含 [M5Unified](https://github.com/m5stack/M5Unified/blob/9aac9ffe76ad186583d9a155dc45bb98e551976c/src/utility/Power_Class.inl#L3860-L3966) 的原 getBatteryLevel，Linux ARM64 用 C++17 编译 S3 路径，设为 StopWatch 和 M5PM1。getBatteryVoltage 替身逐个输入 0 至 4500。3300、3700、4099、4100、4150 依次返回 0、50、99、100、100。期望满电阈值和实际放电曲线待厂商确认。

使用 [M5PM1](https://github.com/m5stack/M5PM1/tree/315d2899c863ae34b59197392b9f4c59490751ef) 原 _snapshotAw8737a 回放 0x53 的 256 种寄存器值，低 5 位作 GPIO，第 5 至 6 位作 NUM。readTemperature 调用 analogRead 的通道 6，替身输入 250，返回 250，原始单位待确认。[两份中文 PDF](evidence/manual.json)分别来自 StopWatch 页与仓库 docs。用 pypdf 逐页搜索去空白文本，页号从 1 起。芯片电气行为和单位换算没有实测。
