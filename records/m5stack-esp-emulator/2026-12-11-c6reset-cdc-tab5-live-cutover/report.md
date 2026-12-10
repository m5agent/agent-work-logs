# 常驻服务切换到平台 b389de28

执行日期 2026-12-11（UTC+08:00）。三个常驻监听器由用户财产（服务属主）明确授权
更新；主 Device Service 与固件复核 Device Service 只做只读检查，功能验证全部在
自有端口 19140 的候选实例上完成。

## 目标与上下文

- **目标**：让常驻服务跟随已合并的平台里程碑，包含 #451～#454 与运行时
  `7dfcf70e`；切换前在候选上验证新增行为，失败立即回滚。
- **基线**：常驻为
  `762f863c2da9ab41ba0fedeb65a7613443630d23-native-20261210-stopwatch-reset`
  （运行时 `7d29ed94`）。
- **目标**：`origin/main` = `b389de28bfd143d421a01e081a4f787a4fd2322b`
  （#454 合并提交，其后没有更新的合并）。平台运行时锁
  `scripts/esp32sim-runtime.lock.json` 为 `7dfcf70e`。
- **验收层级**：`build`（发布包组装与完整性）、`transport`（CDC、串口）、
  `device_response`（MQTT CONNACK、DHCP）、`data_behavior`（复位后重新取址）、
  `delivery`（常驻切换与回滚）。物理 `visual_or_physical` 不适用。

## 发布包组装

平台源码用干净 detached worktree 检出 `b389de28` 作为发布包 `source`；运行时
按锁从分叉 `7dfcf70e` 重新构建并打服务补丁：

- `esp32sim` 二进制 `5c3d56f0…`、P4 二进制 `970e9ec4…`，服务补丁 `61b52cbb…`；
  与 PR 记录中的 `8b23d559…` 不同，因为本机构建路径进入 Mach-O/DWARF 元数据，
  源码提交、补丁与锁一致；发布包只登记本机构建产物。
- 6 份 ROM ELF（含 C61 rev100）与 Tab5 C6 四份侧车文件全部匹配锁；
- 浏览器站点用同一运行时提交重新导出：2294 个资产，WASM `e99e0ba6…`，
  站点清单 `3d319a9a…`；构建期只临时覆盖 4 个运行时钉文件并在结束后还原、
  断言工作树干净；
- 官方镜像登记表随包携带（`803441ce…`，136 条镜像哈希），运维开关未改动；
- `runtime-assets.json` 覆盖 561 个运行时文件（`4a6b71b0…`），
  `verify-assets.py` 通过（源码提交、工作树干净、二进制/ROM/侧车/站点/登记表匹配）。

所有重活都在共享 heavy 锁内、`nice -n 10`、`CARGO_BUILD_JOBS=4`。

## 候选验证（端口 19140，独立状态目录与控制凭据）

| 检查 | 结果 | 关键证据 |
| --- | --- | --- |
| 目录契约 | PASS | 45 款设备、44 款 esp32sim 可用、42 款受限默认站点、39 款 UIFlow2 allowlist；Tab5 默认 `restricted` + `allowlist` |
| CoreS3 官方 UIFlow2 默认 | PASS | `cloud_egress: granted`、`MQTT_REPLY 20020005`、443 被拒 |
| NanoC6 官方 UIFlow2 默认 | PASS | 同上 |
| Tab5 官方 UIFlow2 默认 | PASS | `granted`、`MQTT_REPLY 20020005`、启动期无 `cloud egress revoked` |
| CoreS3 `network: null` | PASS | `DISABLED`、`cloud_egress: disabled` |
| CoreS3 Arduino（负控） | PASS | `denied: unrecognized_image`、`restricted` |
| CoreMatrix | PASS | `ESP-ROM:esp32c61`、16×16 彩色帧、网络 `DISABLED` |
| NanoC6 来宾 `machine.reset()` | PASS | 复位计数 `0→1`、再次出现 C6 ROM banner；复位前后均 `C6_WIFI True`、`C6_MQTT_REPLY 20020005`、授权保持 `granted` |
| CoreS3 原版菜单 → CDC REPL | PASS | 点击 `APP. RUN`/`RUN (ONCE)` 后经 USB OTG bulk IN 收到 `>>> `，`print("CORE_S3_MENU_REPL", 21*2)` 返回 `CORE_S3_MENU_REPL 42`；4 KiB 输出逐字节保持、多行粘贴输出 `CDC_PASTE 42`；关闭虚拟 USB 后传输 409 |
| StopWatch 原版冷启动配网 | PASS | 六步导航全部接受、`WifiStation: Got IP`、2 次 DORA、4 条双向 TCP、Connected 画面 SHA-256 与记录一致 |
| 站点复选框 | PASS | 服务首页与本地导出逐字节一致并含网络复选框 |

CoreS3 原版 REPL 用平台内置回归
`tests/firmware/cores3_stock_repl/run_service.py` 执行，镜像为 M5Burner 官方
v2.5.5（输入 `60441fe0…`，16 MiB 补零 `9867ac7f…`），会话 `reset_count=0`，
导出 10 成员 ZIP，`purge=0` 停止后租约释放、CDC 历史仍可读。

### 主机网络条件（重要）

运行候选时，本机网络无法到达登记表默认的 `https://dns.google/resolve`
（TCP 可连、TLS 握手超时），来宾拿不到 DNS 答案，首轮候选的 CoreS3/NanoC6/Tab5
云端检查因此 FAIL（会话本身正常，`WIFI_PROBE True`，只是 `getaddrinfo` 返回
`OSError: -202`）。改用文档化的运维覆盖
`M5_ESP32SIM_UIFLOW_DNS_HTTPS=https://dns.alidns.com/resolve` 后，三个官方镜像
均解析到公共地址并取得 `granted` 与 CONNACK。该覆盖只用于候选进程环境，发布包
和三个常驻启动器保持仓库默认解析器，未改配置；常驻服务在当前主机网络下的
默认解析路径因此为 NOT RUN。

## 切换

切换前两个 Device Service 均为 0 活动会话、0 租约，复核队列无 queued/running
任务，8790 复核控制进程 PID `73288` 不变。脚本先把三个已安装启动器备份到发布包
`backups/`，再逐个替换并只读复核。

**第一次应用失败并自动回滚**：复核 Device Service 已切换并验证通过后，局域网
网关 `launchctl bootstrap` 返回 `Bootstrap failed: 5: Input/output error`（bootout
后立即重建同一 label 的瞬时错误）。脚本按设计自动回滚复核 Service 与网关，
8787 尚未改动；两个回滚后的监听器均验证回退到旧发布包。判定为竞态而非产物
问题后，给网关重建加入 30 s 重试窗口，重新生成包内资产哈希并再次应用。

| 监听器 | 首次切换前 PID | 第二次应用前 PID | 切换后 PID |
| --- | --- | --- | --- |
| 复核 Device Service（18853） | 47006 | 4680（回滚后） | 4839 |
| 局域网网关 | 47097 | 4642（回滚后） | 4867 |
| 主 Device Service（8787） | 47132 | 47132 | 4887 |

**第二次应用成功，最终 APPLIED**。`ps eww` 中三个进程只引用
`b389de28…-native-20261211-c6reset-cdc-tab5`，旧发布包路径出现 0 次。

## 切换后只读复核

- 8787 与 18853 `/api/v1/health` 正常，活动会话 0、租约 0、worker `ready`；
- 两处 `public-site-manifest.json` SHA-256 均为 `3d319a9a…`，与发布包字节一致；
- 8787 目录：45 款设备、42 款受限默认站点、39 款 UIFlow2 allowlist；Tab5 为
  `restricted` + `allowlist`，CoreS3/NanoC6 保持 `restricted`，CoreMatrix 无默认；
- 站点首页与 `platform/web/index.html` 均包含网络复选框；
- 局域网 HTTP 8787/18787 返回 200；HTTPS 18788 返回 200 且
  `Cross-Origin-Opener-Policy: same-origin`、`Cross-Origin-Embedder-Policy:
  require-corp`，用页面下发的根 CA 校验链与地址 SAN 通过；`/lan-trust` 返回 200；
- 网关转发的浏览器 runtime（`a8114507…`）与 WASM（`e99e0ba6…`）哈希均与新包一致；
- 切换后两个服务再次回到 0 活动会话、0 租约。

## 回滚

新发布包根目录 `rollback-command.txt` 调用 `cutover-launchd.py --rollback`，从
`backups/` 恢复 `762f863c…-native-20261210-stopwatch-reset` 的三个启动器与站点
摘要；本次最终未使用（第一次应用时脚本自动回滚过一次）。

## 清理

- 删除运行时构建工作树（`7dfcf70e`，干净 detached HEAD，无进程占用）；提交
  对象保留在分叉仓库，未创建或删除本地分支；
- 删除候选 WASM 构建缓存、候选状态目录与下载的固件输入，保留候选证据 ZIP、
  CoreS3 REPL 摘要与 StopWatch Connected 帧；
- 发布包目录审计：15 个历史发布包全部仍被启动器备份、回滚脚本、上一轮清理
  摘要或运行进程引用，无“无引用”包，因此未删除任何旧发布包；其他 agent 的
  工作树未触碰。

## 未覆盖

- 物理硬件、射频、功耗与电气行为 `NOT RUN`；
- 局域网网关上的浏览器 WASM 来宾实际运行 `NOT RUN`，只读校验了资产与隔离头；
- 常驻服务上的 `M5_ESP32SIM_UIFLOW_CLOUD=0` 运维开关 `NOT RUN`；
- 常驻服务在仓库默认 `dns.google` 解析器下的实时云端会话 `NOT RUN`：本机网络
  当前阻断该端点；候选用文档化覆盖验证了授权/撤权与 MQTT 路径；
- 切换后未重跑 45 款全矩阵；功能证据来自候选抽样与各 PR 的合并前验证。

## 环境与命令

macOS ARM64，Python 3.13.15；重活均在共享 heavy 锁内、`nice -n 10`、
`CARGO_BUILD_JOBS=4`。主要命令（发布包内）：

```sh
# 运行时构建（分叉 7dfcf70e）
lockf -k ~/.cache/m5agent/heavy.lock nice -n 10 python3 source/scripts/bootstrap-esp32sim-runtime.py \
  --output-dir native-esp32sim --source <esp32sim worktree> --rom-dir <上一包 roms> \
  --with-classic --with-c6 --with-c61 --with-corep4x --tab5-c6-build <上一包 tab5-c6>
# 浏览器导出
lockf -k ~/.cache/m5agent/heavy.lock nice -n 10 python3 candidate-validation/build-browser.py \
  <esp32sim worktree> <上一发布包> .candidate-private/browser-build
# 候选检查（云端检查加了主机网络可用的 DoH 覆盖）
M5_ESP32SIM_UIFLOW_DNS_HTTPS=https://dns.alidns.com/resolve python3 candidate-validation/candidate-check.py
python3 verify-assets.py
python3 cutover-launchd.py --prepare
python3 cutover-launchd.py --apply
python3 cutover-launchd.py --verify-live
```
