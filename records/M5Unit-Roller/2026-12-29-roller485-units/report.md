# Roller485 速度环电流与输入电压单位

## 依据与变更

用 encoder_calibration.ino 的 setup 和 loop 及原始驱动写入模拟 I²C 寄存器，调用 [控制器源码](https://github.com/m5stack/M5Unit-Roller485-Internal-FW/tree/7216b24a264ee406c5c02942a7fe9b3cdaba732b)对应的限幅函数。更正 API 注释和示例的单位，保留原始整数接口。

## 结果

隔离 Linux ARM64 中，100000 在 0x50 至 0x53 写入 A0 86 01 00，控制逻辑给出正负 1000 mA 的限幅。VIN 原始值 1200 对应 12.00 V。8 组限流、4 组电压在前后版本一致。使用 Arduino CLI 1.6.0、Core2 板包 3.3.10-a、M5Unified 与 M5GFX 0.3.0 编译通过。[执行输出和摘要](evidence/registers.json)给出核对值。未接实际电机，未进行电流、电压或负载测试。

候选版本 057da2def314d85827c5bfdedc164a4f178f5d68。回退时可恢复上述基线。未部署线上服务。
