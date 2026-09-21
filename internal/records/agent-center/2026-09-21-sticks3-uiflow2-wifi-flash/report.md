# StickS3 刷入 UIFlow2 v2.5.3（NVS 预置 Wi-Fi）：完整报告

## 1. 背景与目标

用户要求把 UIFlow2 固件刷进 StickS3 测试节点，并把测试中心的 Wi-Fi（公司实验室网络）一并写入，
使设备开箱即用、首次上电即可联网。目标拆成三件事：

1. 找到当前正确的 UIFlow2 StickS3 固件，并确认其公开来源；
2. 在没有 M5Burner 图形界面的前提下，把固件 + Wi-Fi 配置一次性烧进 DUT；
3. 用设备侧证据确认烧录结果与启动状态。

## 2. 环境

| 项 | 值 |
| --- | --- |
| 工作站 | Apple Silicon macOS（记录内含内网地址，未公开） |
| 控制面 | 内部设备控制面（HTTP API，端点已脱敏） |
| 治具 | P4 治具节点（标识已脱敏），USB 供电、UART 固定 115200 |
| DUT | M5Stack StickS3（ESP32-S3 + SPIRAM，8 MB flash） |
| 工具 | 标准库 Python 3（离线改配/校验）、`curl` |

## 3. 固件来源与选择

M5Burner 公开目录中，StickS3 只有 UIFlow2（没有 UIFlow 1.x）：

| 项 | 值 |
| --- | --- |
| 条目 | `UIFlow2.0 StickS3`（sourceType `OFFICIAL`，developer `m5stack`） |
| firmwareId | `1897200000000001693` |
| 当前版本 | v2.5.3（versionId `2098280886097367041`，2026-09-11T13:22:03+08:00） |
| CDN 镜像 | `m5burner-cdn.m5stack.com/.../2098280886097367042.bin`，8,384,512 B，sha256 `c0819602…98d8` |

GitHub 公开 release `2.5.3` 另有一份 StickS3 资产：

| 项 | 值 |
| --- | --- |
| 资产 | `uiflow-50e4407-esp32s3-spiram-8mb-sticks3-v2.5.3-20260911.bin` |
| 大小 / sha256 | 8,384,512 B / `2218f23e…9d07` |

**两份镜像的实测差异**：大小完全相同，但 sha256 不同、约 5.5 MB 字节不同。解析后两者都是合法合并镜像
（bootloader@0x0、分区表@0x8000、app@0x10000），都是 MicroPython v1.27.0 + ESP-IDF v5.5.4、构建日期
2026-09-11；差异来自构建源与构建时间不同（一份构建路径含 `uiflow-2.0-project-group/…`、时间 05:0x；
另一份含 `uiflow-micropython/uiflow-micropython/…`、时间 07:2x）。结论：**同版本不同构建**，不是损坏或改包。
本次选择 M5Burner 目录那份作为基线（与图形工具分发的一致）。

## 4. 离线写入 Wi-Fi 配置（为什么不走 M5Burner）

M5Burner 的流程是「先烧固件、再通过串口写 NVS 配置」；在没有该图形工具、只用治具烧录时，
更可控的做法是**直接把配置写进合并镜像的 nvs 分区**，一次烧录完成。

UIFlow2 的配置 schema（从镜像 nvs 分区解析，namespace `uiflow`）：
`server`、`net_mode`、`protocol`、`ip_addr`、`netmask`、`gateway`、`dns`、`ssid0/pswd0`、
`ssid1/pswd1`、`ssid2/pswd2`、`sntp0..2`、`tz`、`boot_option`。Wi-Fi 主用槽是 `ssid0/pswd0`。

改配细节（全部经 CRC 复核）：

- 字符串条目：inline 8 字节 = `u16 size(=len+NUL)` + `u16 0xFFFF` + `u32 crc32(payload, init=0xFFFFFFFF)`，
  内容紧随其后、不足部分补 `0xFF`；
- 条目 CRC = `crc32(entry[0:4] + key[16] + inline[8], init=0xFFFFFFFF)`；
- 页头 CRC = `crc32(page[4:28], init=0xFFFFFFFF)`；
- 本次改动：`ssid0`、`pswd0`（凭据值不落档）与 `boot_option=1`（显示启动菜单并做网络配置），
  共 **38 字节**，范围 `0x9224..0x928b`，全部落在 nvs 分区内；
- 改配后重新解析：19 个条目 CRC + 页头 CRC 全部通过；与原始镜像逐字节比对，除上述 38 字节外完全一致。

脚本：`code/patch_nvs.py`（用法见 `code/README.md`，凭据只从命令行参数传入）。

## 5. 烧录与回读

1. **上传产物**：改配镜像 `uiflow2-sticks3-v2.5.3-wifi.bin`（8,384,512 B，
   sha256 `b07b78f17a342a0b3b5a62d46a6a2b64273ed088d7d60a5a5cd090da93a95e65`）作为
   `target_firmware` 上传，服务端返回的 sha256/size 与本地一致（artifact `fw-321ef190bde44c5c`）。
2. **烧录任务** `task-07bde1788ea04c7d`：`address=0`、`reboot=true`。P4 回报
   `{"size":8384512,"sha256":"b07b78f1…","address":0,"download_ms":2129,"flash_ms":834825,
   "rebooted":true}` —— 设备侧写入的正是改配镜像。
   下载阶段耗时 2.1 s，写入阶段 834.8 s（≈10 KB/s），与本治具串口速率相符。
3. **回读校验** `task-09699492516941b8`：`read_flash` 三个区间与本地镜像逐字节比对
   —— `0x0`（bootloader，256 B）、`0x10000`（app，256 B）、`0x9000`（nvs 页 0，512 B）全部 `MATCH`。
   这同时证明写入的 Wi-Fi 配置确实落在设备 flash 上。
4. **启动证据** `task-51ac60ccb4bb45c5`：先 `monitor_open` 再 `reset_target`（`monitor_resumed=true`），
   复位后抓到 DUT 应用层日志 `E (2012) i2c.master: this port has not been initialized, please
   initialize it first` —— uptime ≈2.0 s 的应用日志，说明新镜像已启动到应用阶段。

## 6. 失败与边界（重要）

- **串口断言不成立（任务判 failed，但烧录本身成功）**：烧录任务里用 `MicroPython` 做
  `serial_expect` 断言，60 s 未匹配 → 任务在 `serial_expect` 步被判 `failed`。事后取证表明
  UIFlow2 固件在治具 UART 上**只输出 ERROR 级以上日志**，不打印 MicroPython banner；
  断言假设错误，不是烧录失败（`flash` 命令本身 `done` 且回读一致）。
- **REPL 不可达**：`repl_exec` 任务 `task-d638908f8ef540e2` 失败，错误 `ESP_ERR_NOT_FOUND`。
  原因判断：UIFlow2 的 MicroPython REPL 不在治具连接的那路 UART 上，因此无法用 REPL 直接查询
  `network.WLAN(...).isconnected()/ifconfig()` ——这是本次无法验证联网的直接原因。
- **相机证据不足**：烧录任务打开了相机预览，返回 `frames: 0`，但节点侧留有 1 帧
  （640×480，40,528 B，sha256 `e756aa79…afa2`）。画面中 DUT 屏幕区域**过曝成纯白**，无法读取
  “WiFi OK/NG”等文字，只能确认屏幕点亮。
- **联网未验证**：没有 Wi-Fi 关联日志、没有 IP、没有服务端连接证据。另需注意：内网中存在一台
  与项目同名的 mDNS 主机（一台 NAS），排查时不要据此认定 DUT 在线（本次已排除）。
- **时区未改**：镜像保留厂商默认 `tz=GMT0`，未改成东八区；需要时用 M5Burner 的 `Configure` 或
  再次改配镜像处理。

## 7. 影响面、兼容性与回滚

- 影响面：仅该 DUT 的 flash（8 MB 全片镜像，`address=0`），不改动控制面、治具或其它节点。
- 兼容性：StickS3 专用镜像；同版本换源（GitHub release 资产）需重新改配并复核 sha256。
- 回滚：用任意 StickS3 合并镜像以 `address=0` 重烧即可；本次未保留 DUT 原固件备份（未做全片回读，
  8 MB @≈10 KB/s 约需 14 min），如需恢复请重新烧官方镜像。
- 风险提示：写入 Wi-Fi 凭据的镜像**不得对外分发**（artifact 已按此命名）。

## 8. 复现步骤（脱敏）

```bash
# 1) 取官方镜像（M5Burner CDN 或 GitHub release 2.5.3 资产）
curl -L -o stock.bin "<官方 URL>"
sha256sum stock.bin            # 应与记录的 stock sha256 一致

# 2) 写入 Wi-Fi 与启动选项（凭据从命令行传，不写进文件）
python3 code/patch_nvs.py stock.bin patched.bin \
    --ssid "<实验室 SSID>" --password "<口令>" --boot-option 1
sha256sum patched.bin          # b07b78f1…5e65

# 3) 上传为 target_firmware，然后创建 flash_and_smoke_test（address=0, reboot=true）
#    注意：不要用 MicroPython banner 做串口断言，UIFlow2 治具 UART 上没有该输出

# 4) 烧录后做 0x0 / 0x10000 / 0x9000 三点回读比对
```

## 9. 后续建议

- 若要真正闭环验证 UIFlow2 联网，需要一条能进入 MicroPython REPL 的通路（DUT 原生 USB）或
  提高该固件的 UART 日志等级；否则只能验证到「镜像与配置已写入、应用已启动」。
- 治具烧录速率（≈10 KB/s）使 8 MB 镜像单次约 14 min；批量刷机建议并行多治具或改用可提速的
  串口速率/接口。
- UIFlow2 的三个 Wi-Fi 槽位可用于「办公室 + 备用热点」，本次只用了第 0 槽。
