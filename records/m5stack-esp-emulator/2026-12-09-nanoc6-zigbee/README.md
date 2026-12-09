# NanoC6 原版 Zigbee 地址与离网重入

- 日期 `2026-12-09`
- 工作类型 `code_change`
- 原版固件 `a736daf26ca51983bf6a9bd30dd79c3148631291edf50acea1b8f29600183504`
- esp32sim 源码 `42923f13f4611baeee24f9780faa6a25233f536e`
- 平台源码 `19725f932b990d6e89ab80ccacbdfdc61a85558e`
- 环境 Apple Silicon，C6 ROM，直连 Cooja 与隔离 Device Service 双租约

## 结论

原版 NanoC6 light 在两条 virtual-device validation 路径通过入网、On/Off/On、ZDO Mgmt_Leave、重入后的 IEEE 查询和 Off。GPIO20 的 WS2812 蓝/灭输出跟随命令。原版 IEEE 地址与 eFuse 派生地址、MAC 寄存器和关联帧一致。

- [报告](report.md)
- [机器可读记录](run.json)
- [脱敏证据](evidence/summary.json)
- [复现用例](https://github.com/m5agent/m5stack-esp-emulator/tree/19725f932b990d6e89ab80ccacbdfdc61a85558e/tests/firmware/nanoc6_zigbee)

Wi-Fi/BLE 共存、浏览器 WASM、物理设备和 RF 均为 `NOT RUN`。独立 Cooja 运行和双租约的可执行文件哈希见证据。

[独立复核及实际合并 pin](followups/2026-12-09-independent-review/README.md)
