# Unit RTC 自定义引脚 I2C 控制器模式（PR #7）

## 来源与背景

m5stack/M5Unit-RTC#7 由 Cjiio 基于 `develop` 重新提交，替代 m5agent 的 #6，并落实 GOB52 在 #6 的要求：目标分支改为 `develop`、仅保留 `begin()` 相关注释、移除 `getTime()`/`getDate()` 的无关注释。

PR head `05b1ef8f16f9855274f34e3e0df43ee703eec348` 相对 base `45ed91fceb8357e6c2ac5487397f95448ac45f4f` 的 diff：
- `src/Unit_RTC.cpp:37`：`_wire->begin(DEVICE_ADDR, sda, scl, i2c_freq)` → `_wire->begin(sda, scl, i2c_freq)`。
- `src/Unit_RTC.h:65`：新增 `begin()` 注释，保留公开的 SCL、SDA 参数顺序。

该 diff 与此前已验证的 #6 commit `b447b04d73621f548b91ad77bc025b229c5d3b98` 字节级一致（仅基于新 base）。

## 根因与兼容性

Arduino-ESP32 2.0.17 / 3.3.5 的 `TwoWire` 声明中，`begin(int sda, int scl, uint32_t frequency=0)` 为控制器入口，`begin(uint8_t slaveAddr, int sda, int scl, uint32_t frequency)` 为从机入口。原四参数调用选中从机，后续寄存器操作没有控制器效果；三参数调用选中控制器，同时保持外层 `(wire, scl, sda, freq)` 参数顺序不变。

## 验证

- 证据等级：host-level test（PR head 实际源码 + 记录桩）+ 沿用 virtual-device validation（`records/M5Unit-RTC/2026-12-29-controller/`，同一源码变更，QEMU StickC Plus）。
- 主机 A/B：50/100/200/400 kHz 四组自定义引脚在旧代码均进入 slave、`init=0`、时间日期无法往返；PR head 均进入 master、`init=3`、写入和读回 11:58:42 / 2026-12-29。两个默认初始化路径通过。见 `evidence/host-ab.txt`。
- 代码级核对：`begin()` 注释仅一处；未保留 `getTime()`/`getDate()` 注释。

## 未覆盖项

- 未在本机 Device Service 上重跑新 head 的 QEMU 固件；沿用同一源码变更的既有虚拟设备记录。
- 硬件验证、总线电气与 timing 测量 NOT RUN。

## 回滚

单行恢复四参数调用，并移除新增注释即可。
