# StackChan Issue #148：升级 v1.6.2 后 Wi-Fi 报 driver reason 17

- 日期：`2026-12-12`
- 结果：`REVIEW`（code-level verification；硬件 / 虚拟设备 `NOT RUN`）
- 工作类型：`issue`
- 问题来源：https://github.com/m5stack/StackChan/issues/148
- 作者：`Tegretol33`（外部用户）
- GitHub 回复：https://github.com/m5stack/StackChan/issues/148#issuecomment-7646542095
- 公开记录快照：`a26e997e5adf7118f709d799d21b390e5722772f`
- 相关条目：#129（同一 reason 17，2026-11-19 由组织成员关闭）
- 环境：macOS；`m5stack/StackChan @ 8d3675f`（main）只读稀疏克隆；本机 Device Service
  `stackchan` profile 仅做能力查询，未建会话；ESP-IDF `v6.1` / `v5.5.4` 头文件与 Kconfig 对照
- 实机：无 Freebox Ultra + StackChan，`NOT RUN`
- 虚拟设备：`NOT RUN`（见下）

## 结论

`driver reason 17` 是 `WIFI_REASON_IE_IN_4WAY_DIFFERS`：四次握手里的 RSN IE 与关联/beacon
阶段交换的 IE 不一致，站点主动断开。不是密码错误，也不是 5 GHz 提示。固件没有为 17 建分支，
因此落到默认文案 `Wi-Fi connection failed (driver reason 17).`
（`firmware/main/hal/utils/wifi_connect/wifi_failure.h:85-87`）。

“升级前正常”与 v1.6.2 的构建变化吻合：v1.6.2 是首个基于 ESP-IDF 6.1 的 StackChan 固件
（1.6.0 线为 5.5.4，`firmware/sdkconfig.defaults:2`）。IDF 6.1 新增 station 侧
WPA3-compatible / RSN-override 认证模式并默认启用；StackChan 使用零初始化的
`wifi_config_t`，从未设置 `disable_wpa3_compatible_mode`（`wifi_station.cc:72-81`），
所以 1.6.2 会走这条 1.6.0 没有的路径。路由器处于 WPA2/WPA3 过渡模式（Freebox 称为
“WPA3 compatibility”）时，正是 message 3 中 RSNXE 处理不一致可能落到 reason 17 的场景。
这是最可能的触发点，但 AP 侧行为未取得用户串口日志，不能定死。

可执行建议：把 Freebox 2.4 GHz 安全模式改为仅 WPA2-Personal，或建一个仅 2.4 GHz 的 WPA2
guest SSID 重试；手机热点可用（WPA2）与该判断一致。固件侧可评估退出新的 WPA3-compatible
模式，并给 17 单独的错误文案，但无发布日期。OTA 不支持降级，只能 USB + M5Burner 重刷上一版。

## 关键证据

- reason 17 定义：`WIFI_REASON_IE_IN_4WAY_DIFFERS = 17`，注释 “IE differs in 4-way handshake”
  （ESP-IDF 6.1 `esp_wifi_types_generic.h:139`）。
- 固件文案来源：`wifi_failure.h:47-88` 的 switch 无 17 分支，落 `default`（`:85-87`）。
- v1.6.2 为 IDF 6.1：`firmware/sdkconfig.defaults:2`；v1.6.0 同文件首行为 IDF 5.5.4
  （`git diff 94856a7 0808a47`）。
- IDF 6.1 新字段：`wifi_sta_config_t.disable_wpa3_compatible_mode`，说明为退出 WPA3-Personal
  RSN override（兼容模式）AP 的连接、回退 WPA2（`esp_wifi_types_generic.h:592`）；
  `CONFIG_ESP_WIFI_WPA3_COMPATIBLE_SUPPORT` 默认 `y`（IDF 6.1 Kconfig:342-347）。
- IDF 5.5.4 无该字段、无该 Kconfig 符号（grep 计数均为 0）。
- Wi-Fi 连接源码与 sdkconfig 自 v1.6.2 以来未变（`git diff --stat 0808a47..HEAD -- ...` 空输出），
  故 main 上的引用等同于 1.6.2 行为。
- #129 的最后一条组织回复已要求“路由安全模式 + 脱敏串口日志”，与本次判断所需信息一致。

## 未覆盖项

- 硬件 `NOT RUN`：无 Freebox Ultra 与 StackChan 实机，未复现 AP 侧的 IE 不一致。
- 虚拟设备 `NOT RUN` 且不可表达：`stackchan` profile 走 esp32sim + 宿主网络沙箱，review-STA
  仅支持 open / WPA2-PSK（`review_sta_config.py` 的 `SECURITIES`），没有 WPA3 过渡 / RSNXE /
  四次握手 IE 比较模型，无法产生 reason 17。
- 具体是哪一个 IE 在 message 3 不一致，只有用户串口日志可见；未确认 Freebox 当前安全模式。
- 未验证“退出 WPA3-compatible 模式”能否修复该 AP；未做固件改动，未承诺版本。

## 文件

- `report.md`：完整推导、代码位置、IDF 版本对照与回复策略
- `run.json`：结构化记录
- `evidence/01-issue-thread.md`：原帖正文（0 评论）
- `evidence/02-firmware-code.txt`：固件 failure 表、station 配置、sdkconfig 与版本差
- `evidence/03-idf-wpa3-compat.txt`：IDF 6.1 / 5.5.4 的 WPA3-compatible 字段与 Kconfig 对照
- `evidence/04-device-service-stackchan.json`：本机 profile 脱敏摘录（已去 device codes）
- `evidence/05-virtual-device-limit.txt`：虚拟设备为何无法表达该故障
- `evidence/06-issue-129-summary.md` / `06-issue-129-comments.md`：前序条目状态与组织回复
- `evidence/07-reply.md`：GitHub 回复原文
