# 原生 UIFlow2 云端出站常驻发布

## 背景

平台 `main` 合并了两项运行时能力，需要把它们送到三个常驻监听器：

- PR #448（合并 `a78b4ed1`）：ESP32-C6 BLE 链路层加密，运行时 `8c0f0431`；
- PR #449（合并 `241cb863`）：官方 UIFlow2 镜像默认获得**范围受限**的云端出站，
  运行时 `c0c305c5`。

部署提交为 `241cb863339f0b4d42d83ce81bcd3ddaa21db4f4`（切换时 `origin/main`
无更新的合并提交）。PR #450（StopWatch 复位修复）当时仍为 `OPEN`，按约定不等待、不包含。

云端出站的语义（来自 `docs/device-service-api.md`）：
`uiflow2.m5stack.com:1883/TCP` 用于 MQTT，编入 WebREPL 的镜像另加 `:80/TCP`；
启动器解析一次域名（HTTPS DNS JSON，单次 5 秒总预算），只把公网 IPv4 + 协议 + 端口
交给运行时；权限绑定镜像的 Flash 可执行区域，会话内写入相应区域即撤销（`revoked`,
`executable_flash_modified`）；`network: null` 关闭；非官方镜像 `denied`,
`unrecognized_image` 并退回仅本地的受限 AP。

| 监听器 | launchd | 切换内容 |
| --- | --- | --- |
| 主 Device Service 8787 | `com.m5agent.device-service` | `run.sh` 指向新发布包启动器 |
| 复核 Device Service 18853 | `com.m5agent.firmware-review-device-service` | `run.sh` 指向新发布包启动器 |
| 局域网网关 | `com.m5agent.lan-emulator-gateway` | 浏览器导出参数与安装 plist |

复核控制进程（8790 控制器）不属于发布包，保持不变。

## 发布包组装

从干净 worktree 检出平台 `241cb863` 作为发布包 `source`（detached，`git status`
为空）。运行时的构建、ROM、Tab5 C6 sidecar、legacy 复核二进制与 Python 依赖按上一发布包
`f3f88f2e…-native-20261210-default-wifi` 的方式组织，并逐项对照
`scripts/esp32sim-runtime.lock.json` 校验：

- `esp32sim` 由 `scripts/bootstrap-esp32sim-runtime.py` 从 fork 的 `c0c305c5` 重新构建，
  binary `3e6c6f92…`、p4 binary `f2b4cbea…`；
- 6 份 ROM ELF（含 CoreMatrix 使用的 `esp32c61_rev100`）与 lock 一致；
- Tab5 C6 bootloader/分区表/otadata/application 四份文件与 lock 一致。

浏览器导出用同一运行时提交重新构建（Rust 1.99.1、wasm32、`--locked`），
WASM `77f7fb29…`，导出 2294 个资产，站点清单 `b1d5e333…`。构建脚本在平台工作树内
临时把浏览器胶水的 `e603ab27…` 覆盖成 `c0c305c5…`（4 个文件），构建结束后立即
`git checkout` 还原并断言工作树干净，因此发布包内源码仍是可验证的干净检出。

官方镜像登记表就是平台内的 `platform/tools/uiflow-cloud-egress.json`
（`device_service_esp32sim.py` 的 `CLOUD_EGRESS_POLICY`，可用
`M5_ESP32SIM_UIFLOW_CLOUD_POLICY` 覆盖路径），源码检出即随包携带；运维关闭开关为
`M5_ESP32SIM_UIFLOW_CLOUD=0`。`verify-assets.py` 额外断言该文件存在、SHA-256 为
`803441ce…`、两条端点与文档一致、136 条官方镜像哈希覆盖 cores3/nanoc6/corematrix，
并且 lock 的 `service_features` 同时含 `net-allowlist-measured-flash` 与
`c6-ble-link-layer`。三个常驻启动器均未写 `M5_ESP32SIM_UIFLOW_CLOUD=0`。

整包清单 `runtime-assets.json` 覆盖 560 个运行时文件，`verify-assets.py` 通过
（源码提交一致、工作树干净、二进制/ROM/站点清单/登记表全部匹配）。

## 候选验证（代理端口）

在代理端口 19140 启动候选，独立状态目录与 `control.token`，使用官方 UIFlow2 v2.5.5
镜像（上传包 SHA-256 与登记表一致）：

| 设备 | 上传产物 SHA-256 | 规范化 Flash SHA-256 |
| --- | --- | --- |
| CoreS3 v2.5.5 | `60441fe0…` | `9867ac7f…` |
| NanoC6 v2.5.5 | `7f702627…` | `ada8734d…` |
| CoreMatrix v2.5.5 | `5771534c…` | `525d92bc…` |
| CoreS3 Arduino（负控） | `58ea9e95…` | 同上 |

会话在 guest 内执行同一段 MicroPython：读 WLAN 状态、解析 `uiflow2.m5stack.com`、
向 1883 发 MQTT CONNECT、再探 443：

| 检查 | 请求 | 串口（地址脱敏） | `/network` |
| --- | --- | --- | --- |
| CoreS3 默认 | 省略 `network`，`uiflow-live` | `WIFI_PROBE True (…)`、`WIFI_DNS …`、`MQTT_CONNECTED`、`MQTT_REPLY 20020005`、`DENIED_TCP_443 104` | `CONFIGURED`，allowlist，`cloud_egress: granted`，授权 1883 与 80 |
| NanoC6 默认 | 同上 | 同上（同样 5 条标记） | `CONFIGURED`，allowlist，`granted`，只授权 1883 |
| CoreS3 退出 | `network: null` | `WIFI_PROBE False (…)` | `DISABLED`，`cloud_egress: disabled` |
| CoreS3 Arduino | 设备默认 | `ESP-ROM:esp32s3-20210327` | `CONFIGURED`，restricted，`denied: unrecognized_image` |
| CoreMatrix | 设备默认（无无线模型） | `ESP-ROM:esp32c61-eco3-20250228`，16×16 帧可读 | `DISABLED` |

`MQTT_REPLY 20020005` 是 broker 对匿名连接的未授权回复，与 PR #449 的验证证据一致：
它证明 TCP 1883 真正到达厂商主机并完成 MQTT 握手，443 同时被拒绝。

首轮探测用零长度 client id 的 CONNECT，broker 直接关闭连接（空回复）；改为带 client id
的 CONNECT 后稳定拿到 `20020005`。该失败轮次保留在报告里，不作为通过依据。

目录契约：45 款设备、44 款 esp32sim 可用、42 款 `default_station` 为 `restricted`，
其中 39 款同时带 `uiflow2_egress: allowlist`；例外是 m5stick、stickt2、timercamera
（无编入厂商传输的旧板）以及无无线模型的 CardputerZero、CoreMatrix、Core P4X。

候选会话在取得证据 ZIP 后以 `purge=0` 停止，候选服务随后关闭；候选检查只访问代理
端口，不修改常驻状态。

## 切换

切换前三个常驻监听器空闲：主服务和复核服务均无活动会话/租约，复核队列没有
queued/running 任务，8790 复核控制进程 pid 不变。切换脚本先备份三个已安装启动器到
发布包 `backups/`，再逐个切换并做只读复核。**本次第一次应用即成功，没有触发自动回滚**；
上一轮那两处错误的检查条件（对复核服务套用主服务的原生站点断言、在网关 HTTP 根路径找
复选框）已在本轮脚本中修正：复核服务只校验目录与服务本身，复选框只在 HTTPS 工作台
（`index.html`）上检查，另新增 42/39 的网络字段断言。

| 监听器 | 切换前 pid | 切换后 pid |
| --- | --- | --- |
| 复核 Device Service 18853 | 9027 | 8763 |
| 局域网网关 | 9116 | 8789 |
| 主 Device Service 8787 | 9167 | 8809 |

复核控制进程（8790）pid 前后均为 73288；`ps eww` 中三个进程的发布包路径均为
`241cb863…-native-20261210-uiflow-cloud`，旧包路径不再出现。

## 切换后只读复核

- 8787 与 18853 `/api/v1/health`：`m5stack-device-service v1`，活动会话 0，worker `ready`；
- 两处 `public-site-manifest.json` SHA-256 均为 `b1d5e333…`，与发布包字节一致；
- 8787 目录：45 款设备、42 款受限默认站点、39 款 UIFlow2 allowlist，CoreS3/NanoC6 为
  `restricted` + `allowlist`，CoreMatrix 两项为空；
- 站点首页与 `platform/web/index.html` 均包含网络复选框；
- 局域网 HTTP 8787/18787 返回 200；HTTPS 18788 返回 200 且
  `Cross-Origin-Opener-Policy: same-origin`、`Cross-Origin-Embedder-Policy: require-corp`，
  用页面下发的根 CA 校验链与地址 SAN 通过；
- 网关转发的设备清单、浏览器 runtime（`b5423a7c…`）与 WASM（`77f7fb29…`）哈希均与新包一致；
- 切换后两个服务再次回到 0 活动会话、0 租约。

## 回滚

新发布包根目录 `rollback-command.txt` 调用 `cutover-launchd.py --rollback`，从
`backups/` 恢复 `f3f88f2e…-native-20261210-default-wifi` 的三个启动器；本次未使用。

## 清理

- 删除本轮构建用 esp32sim 工作树（`esp32sim-uiflow-cloud`，已构建产物已入包）；
- 删除合并 PR #449 的平台工作树 `uiflow-cloud-egress` 及其分支（确认
  `lsof +D` 与其 `.work/` 无占用、无进程 cwd、分支为 `origin/main` 祖先、仅剩未跟踪
  `node_modules`）；其他 agent 的 `review-450*`、`stopwatch-*` 工作树未触碰；
- 删除候选 wasm 构建缓存、候选状态目录与下载的固件输入，保留候选证据 ZIP；
- 发布包目录审计：13 个历史发布包全部仍被启动器备份、回滚脚本、上一轮清理摘要或
  运行进程引用，无“无引用”包，因此未删除任何旧发布包。

## 未覆盖

- 物理硬件、射频、功耗与电气行为 `NOT RUN`；
- 局域网网关上的浏览器 WASM guest 实际运行 `NOT RUN`，只读校验了资产与隔离头；
- 常驻服务上的 `M5_ESP32SIM_UIFLOW_CLOUD=0` 运维开关 `NOT RUN`（只在代码与候选侧
  确认语义，未改动常驻环境）；
- 切换后未重跑 45 款全矩阵；功能证据来自候选抽样与 PR #448/#449 的合并前验证。

## 环境与命令

macOS ARM64，重活均在共享 heavy 锁内、`nice -n 10`、`CARGO_BUILD_JOBS=4`。
主要命令（发布包内）：

```sh
# 运行时构建（fork c0c305c5）
lockf -k ~/.cache/m5agent/heavy.lock nice -n 10 python3 source/scripts/bootstrap-esp32sim-runtime.py \
  --output-dir native-esp32sim --source <esp32sim 工作树> --rom-dir <上一包 roms> \
  --with-classic --with-c6 --tab5-c6-build <上一包 tab5-c6>
# 浏览器导出
lockf -k ~/.cache/m5agent/heavy.lock nice -n 10 python3 candidate-validation/build-browser.py \
  <esp32sim 工作树> <上一发布包> .candidate-private/browser-build
# 候选检查
CANDIDATE_BASE=<代理端口端点> python3 candidate-validation/candidate-check.py
# 打包校验、备份、切换、复核
python3 verify-assets.py
python3 cutover-launchd.py --prepare
python3 cutover-launchd.py --apply
python3 cutover-launchd.py --verify-live
```
