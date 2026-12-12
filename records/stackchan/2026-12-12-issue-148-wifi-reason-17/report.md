# StackChan #148 完整分析：v1.6.2 后 Wi-Fi driver reason 17

## 1. 条目与现象

- `m5stack/StackChan#148`，英文，作者 `Tegretol33`，创建于 `2026-12-12T06:32:30Z`，0 评论，
  状态 OPEN。
- 现象：升级固件 1.6.2 后，StackChan World App 在 Wi-Fi Info 页显示
  `Configuration failed — Wi-Fi connection failed (driver reason 17).` / `Wi-Fi reason: 17`。
- 路由器：Freebox Ultra（Wi-Fi 7）；手机热点可连；重启无效。
- 作者引用 #129（同为 1.6.2 + reason 17），要求重开 #129。
- #129 状态：2026-11-19 由组织成员 `yuanzhihong1` 关闭，最后回复要求升级最新固件/App，
  若仍复现则提供 app/固件版本、手机型号、路由安全模式与脱敏串口日志。

## 2. 分诊结论

**reason 17 的语义是确定的**：ESP-IDF `wifi_err_reason_t` 中
`WIFI_REASON_IE_IN_4WAY_DIFFERS = 17`，含义为四次握手中的 IE 与
(Re-)Association Request / Probe Response / Beacon 中的 IE 不一致。ESP 文档进一步说明：
站点收到 AP 的该 reason，或站点自己发现四次握手 IE 与关联阶段不一致时都会报 17。
因此它既不是密码错误（那通常是 15/202），也不是 5 GHz 提示（那通常是 201 +
band hint），而是 AP 与 STA 在 RSN/RSNXE 能力上的互操作问题。

**固件为什么只显示通用文案**：`wifiDisconnectFailure()` 的 switch 覆盖了 201/202/
15/204/205/18/19/20/204 等，但没有 17 的 case，于是落到 `default`，拼出
`Wi-Fi connection failed (driver reason N).`。这与用户看到的文案逐字一致。

**“升级前正常”如何解释**：

- v1.6.2 提交 `0808a47` 把工程从 ESP-IDF 5.5.4 升到 6.1（`firmware/sdkconfig.defaults:2`）。
- IDF 6.1 在 `wifi_sta_config_t` 新增 `disable_wpa3_compatible_mode` 位，文档写明：
  该位用于关闭 “wpa3 compatible authmode”，关闭后不再连接 WPA3-Personal RSN override
  （compatibility mode）AP，回退 WPA2 only。
- IDF 6.1 新增 `CONFIG_ESP_WIFI_WPA3_COMPATIBLE_SUPPORT`，默认 `y`；5.5.4 既无该字段也无该
  Kconfig 符号。
- StackChan 在 `connectCurrent()` 里使用 `wifi_config_t config{}` 零初始化，只填 ssid/password
  和 scan/sort，未写 `disable_wpa3_compatible_mode`，也未配置 `pmf_cfg`；因此该位为 0，
  WPA3-compatible 路径默认开启。IDF 6.1 文档还说明该模式下 PMF 不能关闭。
- 结果：1.6.2 会在 WPA2/WPA3 过渡（RSN override）AP 上启用 1.6.0 没有的 RSNXE/PMF 协商路径。
  Freebox 自 2025 年起提供 “WPA3” 与 “WPA3 compatibilité” 两种模式；过渡模式下若 AP 在
  message 3 未保持与 beacon/assoc 一致的 RSNXE，就会触发 17。

**置信边界**：上述是代码级、可复核的触发链，但用户 AP 的实际安全模式与 message 3 内容未知，
所以对外表述为 “most likely trigger”，并给出可一锤定音的 WPA2-only 对照实验，不宣称已定位
根因。

### 排除的替代解释

- 密码错误：应报 15/202，且热点可连、同一密码此前可用。
- 5 GHz / 信号弱：应报 201 或 200，且固件只有在收到 5 GHz hint 时才改文案。
- 仅 1.6.2 的 `WIFI_ALL_CHANNEL_SCAN` 改动：可能改变选中的 BSSID，但 ESP32-S3 只能看 2.4 GHz，
  且 reason 17 是 IE 语义不一致，不是选台/信号问题；不作为主因。
- App 侧问题：固件源码中的文案与用户截图一致，错误来自设备侧驱动事件，不是 App 生成。

## 3. 证据与命令

环境：macOS；`m5stack/StackChan` 稀疏只读克隆（`--depth 50 --filter=blob:none`，
`sparse-checkout set firmware`）；ARM 主机未构建固件。

```bash
# 条目
gh api repos/m5stack/StackChan/issues/148
gh api repos/m5stack/StackChan/issues/148/comments        # 0 条

# 固件版本与代码
git -C /tmp/stackchan-src log --oneline -5
# 8d3675f (main) / 0808a47 v1.6.2
git -C /tmp/stackchan-src diff --stat 0808a47..HEAD -- \
  firmware/main/hal/utils/wifi_connect firmware/sdkconfig.defaults   # 空：1.6.2 后未改
nl -ba firmware/main/hal/utils/wifi_connect/wifi_failure.h | sed -n '42,89p'
nl -ba firmware/main/hal/utils/wifi_connect/wifi_station.cc | sed -n '70,90p'
git -C /tmp/stackchan-src diff 94856a7 0808a47 -- firmware/sdkconfig.defaults

# IDF 对照
curl -s .../esp-idf/release/v6.1/components/esp_wifi/include/esp_wifi_types_generic.h
curl -s .../esp-idf/release/v6.1/components/esp_wifi/Kconfig
curl -s .../esp-idf/v5.5.4/components/esp_wifi/include/esp_wifi_types_generic.h
curl -s .../esp-idf/v5.5.4/components/esp_wifi/Kconfig
grep -n "IE_IN_4WAY_DIFFERS" esp_wifi_types_generic.h        # 139: = 17
grep -n "disable_wpa3_compatible_mode" esp_wifi_types_generic.h  # 592
grep -n -A5 "config ESP_WIFI_WPA3_COMPATIBLE_SUPPORT" Kconfig    # default y

# 虚拟设备能力
curl -s http://127.0.0.1:8787/api/v1/devices/stackchan
grep -n "SECURITIES" platform/tools/review_sta_config.py     # ("open", "wpa2-psk")
```

## 4. 虚拟设备为何不作为证据

本机 `stackchan` profile 是 esp32sim + 宿主网络沙箱，`review-sta` 的 security 仅接受
`open` 与 `wpa2-psk`；设备模型没有 WPA3 过渡 / RSNXE override / 四次握手 IE 比较，
也没有可注入的 802.11 reason code。即使能把 1.6.2 固件跑起来并完成配网，也只能得到
“WPA2 连接成功”，无法产生 reason 17。故 `NOT RUN`，而不是用 host 单测冒充运行验证。

（另：本机无 Freebox Ultra，实机路径同样 `NOT RUN`。若后续要补运行验证，需要一只可控的
WPA2/WPA3 过渡 AP + 一台 StackChan；这不是当前环境能构造的。）

## 5. 对外回复策略

英文（原帖英文），一条评论，结构：结论 → 证据等级 → 可执行对照实验 → 需要作者补充的信息 →
未覆盖项。要点：

1. 17 = IE differs in 4-way handshake；固件无 17 分支，所以是通用文案。
2. 1.6.2 切到 IDF 6.1，新增并默认启用 WPA3-compatible/RSN-override；零初始化配置未关闭它。
3. 先做 WPA2-only 2.4 GHz 对照（或 WPA2 guest SSID）；热点可用与该判断一致。
4. 固件侧可评估 mitigation，但不承诺版本；OTA 无降级，只能 USB + M5Burner。
5. 需要：Freebox 2.4 GHz 安全模式、是否多频同 SSID、失败前后串口日志、报错时机。
6. 说明无法重开 #129，本条足以跟踪同一信号。
7. 明确 hardware / virtual-device `NOT RUN` 及原因。

不关闭 issue，不 push 代码，不改他人仓库。

## 6. 风险与回滚

- 风险：把“最可能触发链”说成“已定根因”会误导用户；回复中使用 “most likely” 并把 AP 侧
  证据列为待补。
- 风险：建议改路由安全模式会降低该 SSID 的安全等级；回复限定为 2.4 GHz、并说明这是对照
  实验/临时措施。
- 本记录无代码改动，无需回滚。
