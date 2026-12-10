# 默认 Wi-Fi 发布包常驻切换

## 背景

PR #447 让原生 esp32sim 会话在省略 `network` 时默认使用受限虚拟 AP（独立 DHCP 与模拟
DNS，禁止宿主出口），`network: null` 关闭。合并提交为
`f3f88f2e907ffdaf0b03000e45dc894999fb9a53`，运行时仍为
`6647ee1b0f923af638447b461299b08086451a7a`，并更新了 Web 工作台的“连接虚拟 Wi-Fi”复选框。

本次把这套代码切到三个常驻监听器：

| 监听器 | launchd | 切换内容 |
| --- | --- | --- |
| 主 Device Service 8787 | `com.m5agent.device-service` | `run.sh` 指向新发布包启动器 |
| 复核 Device Service 18853 | `com.m5agent.firmware-review-device-service` | `run.sh` 指向新发布包启动器 |
| 局域网网关 | `com.m5agent.lan-emulator-gateway` | 浏览器导出参数与安装 plist |

复核控制进程（8790 控制器）不属于发布包，保持不变。

## 发布包组装

从干净 worktree 检出平台 `f3f88f2e` 作为发布包 `source`，独立状态目录。esp32sim 二进制、
ROM、Tab5 C6 sidecar、legacy 复核二进制和 Python 依赖从上一发布包复制，并逐项对照
`scripts/esp32sim-runtime.lock.json` 重新校验哈希：

- `esp32sim` `03f4fa64…`、`esp32sim-p4` `4a6f8060…`；
- 6 份 ROM ELF 与 lock 一致；
- Tab5 C6 bootloader/分区表/otadata/application 四份文件与 lock 一致。

浏览器导出用固定提交重新构建：Rust 1.99.1、`wasm32-unknown-unknown`、`--locked --offline`，
产物 WASM `2252eeb7…` 与上一发布包相同；导出共 2294 个资产，站点清单
`1b2a70e3…` 与上一版不同（`platform/web/index.html` 新增网络复选框，工作台脚本传入
`network`）。构建在共享 heavy 锁内、`nice -n 10`、`-j4` 执行。

整包清单 `runtime-assets.json` 覆盖 559 个运行时文件，`verify-assets.py` 通过：源码提交与
manifest 一致、工作树干净、二进制/ROM/站点清单全部匹配、站点资产可被 `BrowserSite` 加载。

## 候选验证（代理端口）

在代理端口 19140、独立状态目录启动候选，使用上传的官方 UIFlow2 镜像：

| 设备 | 上传产物 SHA-256 | 规范化 Flash SHA-256 |
| --- | --- | --- |
| CoreS3 v2.5.5 | `60441fe0…` | `9867ac7f…` |
| NanoC6 v2.5.5 | `7f702627…` | `ada8734d…` |
| CoreMatrix v2.5.5 | `5771534c…` | `525d92bc…` |

会话在 guest 内执行 `network.WLAN(network.STA_IF).ifconfig()`，串口读回（地址已脱敏）：

| 检查 | 请求 | 串口 | `/network` |
| --- | --- | --- | --- |
| CoreS3 默认 | 省略 `network`，`uiflow-live` | `WIFI_PROBE True (…)`、`WIFI_DNS …` | `CONFIGURED`，restricted，egress deny-all |
| NanoC6 默认 | 省略 `network`，`uiflow-live` | `WIFI_PROBE True (…)`、`WIFI_DNS …` | `CONFIGURED`，restricted |
| CoreS3 退出 | `network: null` | `WIFI_PROBE False ('0.0.0.0', …)` | `DISABLED` |
| CoreMatrix | 设备默认（无无线模型） | C61 ROM 与 UIFlow 启动横幅 | `DISABLED`，16×16 帧可读 |

同类检查同时覆盖目录契约：45 款设备、44 款 esp32sim 可用、42 款 `default_station` 为
`restricted`，例外为 CardputerZero、CoreMatrix、Core P4X；服务页面与发布包
`platform/web/index.html` 字节一致并包含 `serviceNetworkOption`。

候选会话在取得证据 ZIP 后以 `purge=0` 停止，候选服务随后关闭；候选检查只访问代理端口，
不修改常驻状态。

## 切换

切换前三个常驻监听器空闲：主服务和复核服务均无活动会话/租约，复核队列没有 queued 或
running 任务。切换脚本先备份三个已安装启动器到发布包 `backups/`，再逐个切换并做只读复核。

**前两次尝试失败并自动回滚**（回滚脚本恢复原启动器，服务恢复旧包）：

1. 复核服务返回的目录保留 legacy QEMU 默认，不暴露原生 `default_station`，检查脚本误把
   主服务条件套到复核服务上，18853 切换后校验失败，自动回滚。
2. 网关 HTTP 根路径按设计返回会话页（`sessions.html`），复选框只在 HTTPS 工作台
   （`index.html`）中；检查脚本在 18787 上找复选框失败，自动回滚。

两次回滚后 `run.sh`/plist 均恢复旧包字节，服务 pid 与切换前一致。修正为“复核服务不检查
原生默认站点”“复选框只在 HTTPS 工作台检查”后重新应用。

**第三次应用成功**：

| 监听器 | 切换前 pid | 切换后 pid |
| --- | --- | --- |
| 复核 Device Service 18853 | 8288 | 9027 |
| 局域网网关 | 8214 | 9116 |
| 主 Device Service 8787 | 963 | 9167 |

复核控制进程（8790）pid 前后不变；`ps eww` 中三个进程的发布包路径均为新包，旧包路径
不再出现。

## 切换后只读复核

- 8787 与 18853 `/api/v1/health`：`m5stack-device-service v1`，活动会话 0，worker `ready`；
- 两处 `public-site-manifest.json` SHA-256 均为 `1b2a70e3…`；
- 8787 目录：45 款设备、42 款受限默认站点，CoreS3/NanoC6 为 `restricted`、CoreMatrix 为空；
- 站点首页与 `platform/web/index.html` 均包含网络复选框；
- 局域网 HTTP 8787/18787 返回 200，HTTPS 18788 返回 200 且
  `Cross-Origin-Opener-Policy: same-origin`、`Cross-Origin-Embedder-Policy: require-corp`，
  用页面下发的根 CA 校验链与地址 SAN 通过；
- 网关转发的设备清单、浏览器 runtime 与 WASM 哈希均与新包一致；
- 切换后两个服务再次回到 0 活动会话、0 租约。

## 回滚

新发布包根目录 `rollback-command.txt` 调用 `cutover-launchd.py --rollback`，从
`backups/` 恢复 `4fb930cf…` 的三个启动器；本次未使用（前两次失败尝试由同一机制自动完成）。
旧发布包及更早被引用包保留：当前包、回滚目标、以及被回滚脚本或常驻进程引用的包均未删除。

## 未覆盖

- 物理硬件、射频、功耗和电气行为 `NOT RUN`；
- 宿主 NAT、公网出口、云端配对 `NOT RUN`（受限 AP 本身阻断宿主出口）；
- 浏览器 WASM guest 在局域网网关上的实际运行 `NOT RUN`，只读校验了资产与隔离头；
- 切换后未重跑 45 款全矩阵，功能证据来自候选抽样与 PR #447 的合并前验证。

## 环境与命令

macOS ARM64。主要命令（发布包内）：

```sh
# 构建浏览器导出（共享 heavy 锁内）
lockf -k ~/.cache/m5agent/heavy.lock nice -n 10 python3 candidate-validation/build-browser.py \
  <esp32sim 检出> <上一发布包> <构建缓存>
# 候选检查
CANDIDATE_BASE=<代理端口端点> python3 candidate-validation/candidate-check.py
# 打包校验
python3 verify-assets.py
# 备份与切换
python3 cutover-launchd.py --prepare
python3 cutover-launchd.py --apply
python3 cutover-launchd.py --verify-live
```
