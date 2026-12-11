# CoreMatrix C61 Wi-Fi STA 独立复核

- 日期 2026-12-11
- 结果 PASS，virtual-device validation
- 工作类型 pr_review
- 来源 [esp32sim #71](https://github.com/m5agent/esp32sim/pull/71) 与 [平台 #471](https://github.com/m5agent/m5stack-esp-emulator/pull/471)
- 合并版本 esp32sim b34c768a488760c6a06333d8b2709810839f8e35，平台 57177407ae6b1d32ea655de5a4b64cb8b58e3057
- 环境 隔离原生 Device Service、CoreMatrix C61 rev100 ROM、官方 UIFlow2、NanoC6 与固定 ESP-IDF 共存夹具

## 结论

修复 C61 RX 环耗尽后的描述符补链。CoreMatrix 与 NanoC6 保留已保存的 Wi-Fi 设置，匹配的
虚拟 AP 完成 DHCP，不匹配时无租约。CoreMatrix v2.5.5 默认受限会话完成 DHCP、DNS 与 SNTP。
开启云策略后，原版会话获得 granted，来宾匿名 MQTT CONNECT 收到 20020005。

- 原版镜像 5771534cb16108d9333f62c2e249830f9b6e13811ece472a9f639e9371e3cf38，复核运行时 a4c75b75d789fd7d463140c3d08f49e70e8ca300c70cd8d691e727fd9842ec14。
- 默认会话 PCAP 1b273336c968a94ad9b05cc94cfed1ec625575a721693f655ce42f1c20b1651c，来宾打印 NET08_NTP 48 LOCL net08ntp。
- 显式离线时 CPU 复位原因 12，NVS 两项读回，RX DMA 和租约均为零。
- v2.5.4 离线点阵、216 字节 USB REPL、九组输入与 C6 三组共存对照通过。

## 文件

- [审查依据、复现和验证边界](report.md)
- [执行记录](run.json)
- [脱敏证据](evidence/net08-independent-summary.json)
- [原始实现记录](../../README.md)

真机与 RF、CoreMatrix BLE、浏览器 Wi-Fi、云端认证配对和下发为 NOT RUN。
