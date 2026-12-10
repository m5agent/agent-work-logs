# StopWatch 复位修复常驻发布

## 背景

平台 PR #450 把 StopWatch Demo Plus 原版固件的 Wi-Fi 设置门户与保存重启接到
esp32sim，并在运行时侧修复两处复位缺陷：

- 主机 `RST_POWERON` 按断电语义清除内部 SRAM 与 RTC 域（ESP32-S3）；
- 来宾重启后，虚拟 AP 丢弃上一会话已死 station 的关联与待发队列。

合并提交为 `762f863c2da9ab41ba0fedeb65a7613443630d23`，运行时钉在
`7d29ed945cec3066def4c1d7b05c6375e34c40d4`（tag
`m5-milestone-stopwatch-reset-20261210`）。本次授权把三个常驻监听器从
`241cb863…-native-20261210-uiflow-cloud` 升级到该提交；切换时 `origin/main`
正是该 SHA，没有更新的合并提交。

## 发布包组装

平台用干净 detached worktree 检出 `762f863c` 作为发布包 `source`，运行时的构建、
ROM、Tab5 C6 sidecar、legacy 复核二进制与 Python 依赖沿用上一发布包的组织方式，
并逐项对照 `scripts/esp32sim-runtime.lock.json`：

- `esp32sim` 由 `scripts/bootstrap-esp32sim-runtime.py` 从 fork 的 `7d29ed94`
  重新构建（含服务补丁 `61b52cbb…`），binary `5bb9be98…`、P4 binary `4898c6f2…`；
- 6 份 ROM ELF（含 CoreMatrix 使用的 `esp32c61_rev100`）与 lock 一致；
- Tab5 C6 四份文件与 lock 一致；
- 浏览器导出用同一运行时提交重新构建（Rust 1.99.1、wasm32、`--locked`），
  WASM `9919dda3…`，2294 个资产，站点清单 `636b6720…`；构建脚本临时覆盖浏览器
  胶水中的运行时钉（4 个文件），构建后立即还原并断言工作树干净；
- 官方镜像登记表就是平台内的 `platform/tools/uiflow-cloud-egress.json`
  （`803441ce…`，136 条镜像），随包携带；`M5_ESP32SIM_UIFLOW_CLOUD` 运维开关
  未改动。

整包清单 `runtime-assets.json` 覆盖 561 个运行时文件，`verify-assets.py` 通过
（源码提交一致、工作树干净、二进制/ROM/站点清单/登记表全部匹配）。

本次重新构建的 binary 与 PR 记录中的 `ae0f1c3d…` 不同，因为构建目录路径进入
Mach-O/DWARF 元数据；来源提交、服务补丁与 lock 均一致。

## 候选验证（代理端口 19140）

在代理端口 19140 启动候选，独立状态目录与独立控制凭据文件，固件 SHA 与登记表一致：

| 检查 | 结果 | 关键证据 |
| --- | --- | --- |
| StopWatch 原版冷启动配网 | PASS | 六次导航输入全部接受；`dhcp/arp/http/submit/done/exit/station_dhcp/station_arp/after_exit` 全 true；2 次 DORA、4 条双向 TCP 流；串口 `POWERON`→`Config exit requested from web`→`Starting station`→`Got IP`；最终面板 SHA 与已记录的 Connected 画面 `96fc712a…` 完全一致；停机会话后 fixture `released=true` |
| CoreS3 官方 UIFlow2 默认 | PASS | `cloud_egress: granted`，`MQTT_REPLY 20020005`，443 被拒 |
| NanoC6 官方 UIFlow2 默认 | PASS | 同上 |
| CoreS3 `network: null` | PASS | `DISABLED`，`cloud_egress: disabled` |
| CoreS3 Arduino（负控） | PASS | `denied: unrecognized_image`，本地上限 AP |
| CoreMatrix | PASS | `ESP-ROM:esp32c61`，彩色帧，网络 `DISABLED` |
| 目录契约 | PASS | 45 款设备、44 款 esp32sim 可用、42 款受限默认站点、39 款 allowlist |
| 站点复选框 | PASS | 服务返回的首页与本地导出字节一致，含网络复选框 |

原版镜像为 Demo Plus V0.6-OPT，源 SHA-256
`606aac7831cb4ca2bd45fdac40f0755fc918d1c7772caeaafa7965ef72c64bac`，NVS 从空
Flash 开始。冷启动门禁使用 `tests/network/stopwatch_provisioning/` 的六步导航记录
和 Connected 画面；保存重启（`POST /reset`）本轮未在候选上执行。

候选会话先导出证据 ZIP，再以 `purge=0` 停止；候选服务随后关闭，未修改常驻状态。

## 切换

切换前三个常驻监听器空闲：两个 Device Service 均无活动会话/租约，复核队列没有
queued/running 任务，8790 复核控制进程 PID 不变。切换脚本先备份三个已安装启动器到
发布包 `backups/`，再逐个切换并做只读复核。**本次第一次应用即成功，没有触发自动回滚。**

| 监听器 | 切换前 PID | 切换后 PID |
| --- | --- | --- |
| 复核 Device Service（18853） | 8763 | 47006 |
| 局域网网关 | 8789 | 47097 |
| 主 Device Service（8787） | 8809 | 47132 |

`ps eww` 中三个进程均只引用 `762f863c…-native-20261210-stopwatch-reset`，旧包路径
出现 0 次。

## 切换后只读复核

- 8787 与 18853 `/api/v1/health` 正常，活动会话 0、租约 0、worker `ready`；
- 两处 `public-site-manifest.json` SHA-256 均为 `636b6720…`，与发布包字节一致；
- 8787 目录：45 款设备、42 款受限默认站点、39 款 UIFlow2 allowlist；StopWatch 的
  `runtimes.esp32sim.fixed_softap_profile` 为 `stopwatch-open-softap-provisioning`，
  `backend_ready=true`；
- 站点首页与 `platform/web/index.html` 均包含网络复选框；
- 局域网 HTTP 8787/18787 返回 200；HTTPS 18788 返回 200 且
  `Cross-Origin-Opener-Policy: same-origin`、`Cross-Origin-Embedder-Policy: require-corp`，
  用页面下发的根 CA 校验链与地址 SAN 通过；`/lan-trust` 返回 200；
- 网关转发的浏览器 runtime（`f863e7ea…`）与 WASM（`9919dda3…`）哈希均与新包一致；
- 切换后两个服务再次回到 0 活动会话、0 租约。

## 回滚

新发布包根目录 `rollback-command.txt` 调用 `cutover-launchd.py --rollback`，从
`backups/` 恢复 `241cb863…-native-20261210-uiflow-cloud` 的三个启动器；本次未使用。

## 清理

- 删除本轮 esp32sim 构建工作树（已构建产物入包）；
- 删除 PR #450 遗留的三个评审工作树（`stopwatch-review-450`、`stopwatch-review-56`、
  `stopwatch-review-base`）：`lsof +D` 无占用、无进程 cwd、tracked/untracked 均干净，
  两个 PR（平台 #450、fork #56）已合并；三者均为 detached HEAD，删除工作树不删除
  提交对象，也没有创建或删除本地分支；
- 删除候选 wasm 构建缓存、候选状态目录与下载的固件输入，保留候选证据 ZIP 与
  StopWatch Connected 画面；
- 发布包目录审计：14 个历史发布包全部仍被启动器备份、回滚脚本、上一轮清理摘要或
  运行进程引用，无“无引用”包，因此未删除任何旧发布包。其他 agent 的
  `c6-reset-platform`、`c6-reset-runtime` 工作树未触碰。

## 未覆盖

- 物理硬件、射频、功耗与电气行为 `NOT RUN`；
- 候选上的 StopWatch 保存重启（`POST /reset` 后首启回连）`NOT RUN`：本任务门禁是
  冷启动配网，保存重启已由 PR #450 的合并前验证覆盖；
- 局域网网关上的浏览器 WASM guest 实际运行 `NOT RUN`，只读校验了资产与隔离头；
- 常驻服务上的 `M5_ESP32SIM_UIFLOW_CLOUD=0` 运维开关 `NOT RUN`；
- 切换后未重跑 45 款全矩阵；功能证据来自候选抽样与 PR #450 的合并前验证。

## 环境与命令

macOS ARM64，重活均在共享 heavy 锁内、`nice -n 10`、`CARGO_BUILD_JOBS=4`。
主要命令（发布包内）：

```sh
# 运行时构建（fork 7d29ed94）
lockf -k ~/.cache/m5agent/heavy.lock nice -n 10 python3 source/scripts/bootstrap-esp32sim-runtime.py \
  --output-dir native-esp32sim --source <esp32sim worktree> --rom-dir <上一包 roms> \
  --with-classic --with-c6 --with-c61 --with-corep4x --tab5-c6-build <上一包 tab5-c6>
# 浏览器导出
lockf -k ~/.cache/m5agent/heavy.lock nice -n 10 python3 candidate-validation/build-browser.py \
  <esp32sim worktree> <上一发布包> .candidate-private/browser-build
# 候选检查
CANDIDATE_BASE=<代理端口端点> python3 candidate-validation/candidate-check.py
# 打包校验、备份、切换、复核
python3 verify-assets.py
python3 cutover-launchd.py --prepare
python3 cutover-launchd.py --apply
python3 cutover-launchd.py --verify-live
```
