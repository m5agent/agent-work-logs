# StopWatch 刷入 UIFlow2 v2.5.3 并写入固件标记：完整报告

## 1. 背景与目标

用户要求把 UIFlow 固件刷进 stopwatch 测试节点，并**把固件类型写进设备备注**：其它 agent 打开设备时应当能直接看出
“已经刷好 UIFlow”，否则重复刷机会浪费大量时间（UIFlow 镜像大、治具串口慢，单台 16 MB 镜像约 27 分钟）。

## 2. 环境

| 项 | 值 |
| --- | --- |
| 工作站 | Apple Silicon macOS |
| 控制面 | 内部设备控制面 HTTP API（端点已脱敏） |
| 治具 | P4 治具节点（标识已脱敏），USB 供电、UART 115200 |
| DUT | M5Stack StopWatch（ESP32-S3 + SPIRAM，16 MB flash，圆形屏） |
| 固件来源 | M5Burner 官方条目 `UIFlow2.0 StopWatch` v2.5.3（firmwareId `1897200000000002172`） |

## 3. 镜像与改配

1. 取官方合并镜像：16,773,120 B（16 MB 布局：nvs@0x9000 / phy_init@0xf000 / factory@0x10000 / sys@0x720000 / vfs@0x820000），
   原厂 sha256 `99d6482b…7f8d`（MicroPython v1.27.0 + ESP-IDF v5.5.4 线）。
2. 离线写入 NVS（不改动其它分区）：`ssid0`/`pswd0` = 实验室 Wi-Fi（2.4 GHz），`boot_option=1`（显示启动菜单并联网）。
   - StopWatch 出厂 `boot_option` 本来就是 1，`ssid0/pswd0` 出厂为空串；
   - 共改动 **38 字节**，范围 `0x9224..0x928b`，全部位于 nvs 分区；
   - 改后重新解析：19 个 NVS 条目 CRC + 页头 CRC 全部通过；`nvs` 外零字节差异；
   - 改配镜像 sha256 `973f843ac11eedc439c0872bf38fe39d7da82fa1bd005751fe50879be9e9a780`。
   - 脚本复用 `../2026-09-21-sticks3-uiflow2-wifi-flash/code/patch_nvs.py`（两机型 NVS schema 相同）。
3. 作为 `target_firmware` 上传，服务端回执 sha256/size 与本地一致（artifact `fw-3ee527ab34b24a56`）。

## 4. 烧录与验证

| 步骤 | 任务 | 结果 |
| --- | --- | --- |
| 烧录 | `task-3becf45ac7ed4f12` | `passed`；`address=0, reboot=true`；P4 回报 sha256=`973f843a…`、size=16773120、`download_ms=4185`、`flash_ms=1646707`、`rebooted=true` |
| 回读 | `task-4c1fc93189464e3c` | `passed`；`0x0` / `0x10000` / `0x9000` 三区间与本地镜像逐字节一致 |
| 启动 | `task-d77577f555c54576`（先 `monitor_open` 再 `reset_target`） | `passed`；抓到 uptime≈2.1 s 的应用层日志 |

写入速率 16.77 MB / 27.4 min ≈ **9.9 KB/s**，与同批治具上的 StickS3（≈10 KB/s）一致。

## 5. 编排避坑（两次失败的真实记录）

- `task-9e5a432eabca4951` **failed**：自建计划里手写 `camera_preview_open`，但该操作需要服务端注入的
  `session_id` 与 `upload_url`，手写报 `bad_args`。
- `task-39d5125487b946b9` **failed**：让服务端自动生成“复位 + 相机 + 监视”计划时，监视是在复位之后才打开，
  2 s 处的启动行已被错过 → `serial_expect` 超时（`serial pattern timeout`）。
- 正确做法：**先 `monitor_open` 再 `reset_target`** 才能抓到启动行；需要相机证据时用
  `checks[].camera_evidence` 让服务端自己生成相机操作。

## 6. 备注（notes）写入

设备备注是跨 agent 的固件标记位。本次用 `PUT /api/v1/nodes/{node_id}/config`，只替换 `target.notes`，保留其余字段：

| 节点 | 旧备注 | 新备注（要点） |
| --- | --- | --- |
| stopwatch | `通过5v供电` | UIFlow2.0 StopWatch v2.5.3 + firmwareId + artifact id + 烧录日期 + sha256 + NVS 预置说明 + **保留原供电说明** |
| sticks3 | 空 | UIFlow2.0 StickS3 v2.5.3 + 同样的标记字段（同日补写） |

该格式与 `uiflow-code-test` Skill 的判定一致（它要求 notes 里能看到固件名/版本、artifact ID、烧录日期与 SHA256）。

## 7. 未覆盖项

- **联网未验证**：治具 UART 上只有 ERROR 级日志，没有 Wi-Fi 关联日志；MicroPython REPL 不在该 UART 上，无法运行时查询。
- **屏幕内容未验证**：相机帧显示圆形屏已点亮，但画面过曝，`WiFi OK/NG` 文字不可读（同批 StickS3 相同限制）。
- 未验证 UIFlow2 Web IDE 端到端推流；未验证 StopWatch 上 `import lvgl/m5ui`（LVGL 结论基于源码与镜像静态证据，另见当日分析）。
- 未备份原厂 flash（全片回读 16 MB ≈ 27 min）；回滚方式为重烧任意官方 StopWatch 合并镜像。

## 8. 回滚与风险

- 回滚：重烧官方镜像（`0x0`，merged）即可；NVS 配置随镜像一并被覆盖。
- 风险：改配镜像内含实验室 Wi-Fi 凭据，禁止对外分发；设备备注按脱敏要求不写入口令。
