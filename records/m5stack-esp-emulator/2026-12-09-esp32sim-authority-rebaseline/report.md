# esp32sim 文档基线交付

2026-12-09 的后端决策将 ESP 固件工作集中于 esp32sim。项目状态、Backlog 和
模型缺口登记用原编号记录 QEMU-WASM 的 TB/PIF/OOB、Core2 native-HCI 九实例 ACK、
ADV IRQ 和冻结 esp-emu 的 CLIC/DSI PHY 专项退役。项目快照由原生成器更新。
退役属于排期决定，历史失败仍按当时的固件与执行路径判定。

- ADV 和 AtomS3 Lite 在 esp32sim 的证据覆盖重建 Worker。原硬复位场景仍未验证。
- Tab5 既有同原版 GT911 路径完成显示和输入，DSI 追踪记录 513 次 scanout、
  0 次读取。esp32sim 的 FIFO 读回在 TAB5-01 独立验收。
- NanoC6 原版与 Cooja 对端完成入网和 On/Off。离网、重入网和帧身份仍需验证。
- Core2 的 QEMU 容量确认批仍有一次 ACK panic。esp32sim 对应容量未验证。

[同固件对照](https://github.com/m5agent/m5stack-esp-emulator/blob/c97c5f945aa59754ac70ae7306dec18e05dbce49/docs/esp32sim-backend-benchmark-2026-11-27.md#旧问题复验) · [Core2 容量历史](https://github.com/m5agent/m5stack-esp-emulator/blob/c97c5f945aa59754ac70ae7306dec18e05dbce49/docs/evidence/2026-10-30-core2-concurrent-capacity-boundary/README.md)

## 执行顺序

1. API-01，S3 四种热复位与 RTC_NOINIT，再扩 classic/C6。
2. TAB5-01，通用 DSI 读经 RX FIFO 返回面板数据，验证原版画面与输入。
3. RUNTIME-02，C6 802.15.4 extended address 与原版入网、控制、离网、重入网。
4. RUNTIME-11，同原版 C6 BLE 的 PHY 校准、控制器中断和 AES 回归。

NET-04 / SVC-01 的跨主机验收等待第二台物理执行主机。FW-02 依赖授权的真机、
live eFuse、公钥及生产密钥流程。实体输入和 PaperS3 时序需要匹配真机。

## 验证与回滚

使用 Python 3.12.14，安装 Pillow 和 littlefs-python 0.19.0 后执行
[命令结果摘要](evidence/checks-summary.json) 中的检查。首轮使用主机默认 Node 26.14.0，四个浏览器契约因启动参数不被支持而失败。使用 Node 22.23.5 重跑受影响的三项 unittest（四项浏览器契约），全部通过。全量首轮另外报告 11 项跳过。交付仅涉及 Markdown
与文档契约。运行时逻辑、路由、构建配置和生产服务没有变更。来宾、实机及上线均为
`NOT RUN`。文档需要回滚时可还原[此提交](https://github.com/m5agent/m5stack-esp-emulator/commit/b31286db6fccd9b684376088d049218ae42c18f9)。
