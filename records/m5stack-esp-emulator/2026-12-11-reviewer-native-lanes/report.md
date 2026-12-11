# 固件审查通道迁移至 esp32sim

Device Service SVC-04 在分配租约前返回 HTTP 409 `retired_runtime`。固件审查旧代码在专用通道和失败重试中使用了旧名字。新代码显式创建 `esp32sim` 会话，使用原生目录决定夹具准入。自动 `review-sta` 遭遇明确的夹具拒绝时可以继续原生离线观察，显式夹具保留准入错误。 [接口准入表](https://github.com/m5agent/m5stack-esp-emulator/blob/f53417c189091cc418234380c78f4c08e02d4b9d/docs/device-service-api.md#native-esp32sim-sessions)

| 项目 | 证据 |
| --- | --- |
| Device Service | `f53417c189091cc418234380c78f4c08e02d4b9d` |
| 异动 Reviewer | `0589b7b8029233bdd1d2202fbc877db580c3aee2` |
| esp32sim | `505246cfd0cc42090f537bedc526004b29769efb` |
| Xtensa/C6 二进制 SHA-256 | `b1ca9eef9187d9cc2072e2883ddac2361ffb582fcbdd9528d4907d35c746fc1d` |
| P4 二进制 SHA-256 | `d369d0dabbb944d3eb479ea8321e308871082c2ac56e9f07732d40ded84524c2` |

| 范围 | virtual-device validation |
| --- | --- |
| StickS3 原版配网 | PASS。门户 GET、表单提交、STA 回连和两次 DHCP 租约均在同一会话确认。 |
| Tab5 UserDemo V0.4 | PASS。核对两次面板点击及同会话 I²S1 PCM，录音静音窗口 RMS 为 0/0，播放为 3609.435/4583.315。 [原版发布](https://github.com/m5stack/M5Tab5-UserDemo/releases/tag/V0.4) |
| CoreS3 Joystick | 原生 Port A 挂载及串口 `I2C_JOYSTICK 37 201 1` 已观察。控制器计数不可读，Unit 断言保持 PARTIAL。 |
| StopWatch 配网、Cardputer ADV 固定 SoftAP、NanoC6 restricted SoftAP、CoreS3 review-sta | 会话准入及启动 PASS。完整应用网络数据面 NOT RUN。 |
| NanoC6 BLE | 准入、启动及虚拟 central connect 输入回执 PASS。链路和 GATT 数据面 NOT RUN。 |
| PaperColor 联合配置 | 首次准入成功，BLE 对端因缺少 Bumble 退出，启动 FAIL。补齐依赖后相同请求启动 PASS。专用联合探针的 HTTP/BLE 数据面 NOT RUN。 |
| Core2 2048 | 原版及原启动上下文能启动，六个拖动获回执，棋盘断言 FAIL。最终代码的普通和受管 2048 复审均进入人工复核，创建请求为零。 |
| 独立诊断、旧 SoftAP 门户转发、旧联合选择器、STA 时间、Dial AudioPlayer、通用单声道 PCM | 预期人工复核，创建请求为零。 |
| 退役运行时 | 五个选择器均返回具名 HTTP 409，前后租约为零。 |

## 复现与边界

在隔离状态目录用表中的平台和运行时启动 Device Service。使用 [脱敏摘要](evidence/admission-summary.json) 绑定源固件、规范化 Flash、串口及画面哈希。在独立数据库中用 `Reviewer.run` 执行保存快照，关闭 DSH 和提交。从实时 `/devices`、能力接口及 `/units` 读取准入，记录创建请求和会话证据 ZIP，以 `purge=0` 停止。单测用 Python 3.13 运行 `python3 -W ignore::ResourceWarning -m unittest discover -s tests -v`，698 项通过。

物理设备、Linux 受管 StopWatch 原版/NVS 完整执行、生产部署和 Burner 提交均为 NOT RUN。生产切换须在 reviewer 独立复核后先部署 reviewer，或与启用 SVC-04 的 Device Service 同批部署。
