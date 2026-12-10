# Tab5 MSC/audio/CSI 里程碑常驻服务切换报告

日期：2026-12-11 ｜ 层级：`delivery` + `device_response`/`data_behavior`（虚拟设备） ｜ 结论：PASS

## 1. 目标与授权

- 目标：把本机三个常驻服务从 `b389de28…-native-20261211-c6reset-cdc-tab5` 切换到已合并的
  平台 `main` `f8419d1c2e0ee3df6df8d4ee6d514321b43c9692`，并保留可立即执行的回滚。
- 授权：服务所有者授权“服务跟随已合并里程碑更新、无需逐次确认”；切换只读访问 `8787`/`18853`，
  功能验证在自有端口、独立状态目录和 token 的候选实例上执行。
- 约束：不占用用户测试端口；构建与来宾执行走共享重锁；不提交凭据、内网地址与固件二进制。

## 2. 发布内容

| 项 | 值 |
| --- | --- |
| 平台提交 | `f8419d1c2e0ee3df6df8d4ee6d514321b43c9692` |
| PR | #455 98TAB5 文档、#456 DoH 有序回退、#457 Tab5 USB MSC、#458 C6 共存夹具、#459 Tab5 音频/SD 默认路由与 409、#460 Tab5 CSI/SC2356 |
| esp32sim | `505246cfd0cc42090f537bedc526004b29769efb`（`b1ca9eef…`，P4 `d369d0da…`） |
| 服务补丁 | `61b52cbb…` |
| 浏览器站点 | manifest `44a16bd5…`，wasm `20107927…`，2294 项资源 |
| 云出网登记表 | `23fabf5d…`，136 个官方镜像哈希 |
| 实时 DoH 覆盖 | `https://dns.alidns.com/resolve,https://dns.google/resolve,https://cloudflare-dns.com/dns-query` |

发布目录：`f8419d1c2e0ee3df6df8d4ee6d514321b43c9692-native-20261211-tab5-msc-audio-csi`
（`release-manifest.json` 记录 569 个运行时资产与站点/候选摘要哈希）。

## 3. 构建与组装

- 从干净工作树取 `origin/main` 的 `f8419d1c`，按
  `scripts/esp32sim-runtime.lock.json` 用 `scripts/bootstrap-esp32sim-runtime.py`
  构建原生运行时（`--with-tab5 --with-classic --with-c6`），ROM 与 Tab5 C6 资产按锁内 SHA 校验，
  C61 ROM 按同一锁补入。
- 浏览器站点在锁定运行时提交上重新导出；构建期临时改写 4 个 pin 文件，结束后恢复并确认
  `git status` 干净。
- `verify-assets.py` 复核：569 个运行时资产、2295 个站点文件、运行时 `505246cf`、
  136 个官方镜像哈希、策略 `23fabf5d…`。

## 4. 候选实例（自有端口/状态/token）

候选实例使用发布自带的启动脚本，环境与常驻服务一致，仅端口、状态目录与 token 独立。
14 项检查全部 `PASS`：

| 检查 | 证据要点 |
| --- | --- |
| 目录契约 | 45 台设备，42 个 restricted 默认站点，39 个 UIFlow2 allowlist |
| CoreS3/NanoC6/Tab5 默认云出网 | `cloud_egress: granted`，MQTT CONNACK `20020005`，443 被拒 |
| `network: null` | CoreS3 链路禁用，`cloud_egress: disabled` |
| Arduino 负对照 | `denied: unrecognized_image` |
| CoreMatrix | 无无线默认仍可启动，画面与 ROM 标记存在 |
| NanoC6 `machine.reset()` | 重新关联、重新取址并再次 MQTT |
| Tab5 默认路由/扬声器 | `default_mode: esp32sim`、`sdmmc`；双声道 PCM 左声道五段音 `10000/8000/6000/4000/2000` Hz，右声道静音 |
| Tab5 USB MSC | 来宾读回第 4 扇区与上传镜像 `image[2048:2560]` 一致（`44e995c3…`），`MSC_*` 标记齐全，读后释放租约 |
| Tab5 CSI | 两个注入图案各 3 帧，来宾 CRC/SHA 与 `pattern.py` 独立 oracle 完全一致（`6ef5091c`、`7c9f530f`） |
| Tab5 不支持选项 | `nvs` 返回 409，租约数保持 0 |
| CoreS3 库存菜单 | 进入 USB CDC REPL，计算值 `42`，4 KiB 突发与多行粘贴完整 |
| StopWatch 冷启动 | 库存 Demo Plus 门户可自行完成，串口 `WifiStation: Got IP` |
| DoH 有序表 | 运行进程环境为三解析器有序表；首个解析器指向关闭端口时仍取得地址且命中第 2 个解析器 |

补充：仓库内 `tests/firmware/tab5_usb_msc` 与 `tab5_csi` 运行器还断言运行时 stderr 的
`[usb-hcd]`/`[csi]` 调试轨迹，该轨迹由 `ESP_EMU_DEBUG` 控制。为不改动常驻环境，另起一个
`ESP_EMU_DEBUG=usb_otg,csi` 的候选实例、使用同样字节的资产复跑，两者均 `PASS`，
记录了 `out 31/31`、`in 512/512`、`in 13/512` 传输与每图案 3 次 `dw-gdma=complete`。

## 5. 切换

- 空闲窗口：切换前两次采样均为 0 会话/0 租约，审核队列无 queued/running。
- 备份与基线：三个启动器写入发布目录 `backups/` 与磁盘 `.bak-20261211-tab5-msc-audio-csi`，
  记录切换前 PID 与只读基线。
- 第一次 `--apply`：`18853` 切换后的启动器校验中，切换脚本把“带引号的 export”与“不带引号的赋值”
  比较，触发断言失败；脚本按设计自动回滚到上一发布，三项服务全部恢复到旧启动器并健康。
  修正该断言（只比较解析器 URL 值）后重新生成清单并验证。
- 第二次 `--apply`：`18853` → 网关 → `8787` 依次切换并逐项校验，最终 `APPLIED`，
  审核控制面进程未变化。

## 6. 切换后只读复核

- `8787`、`18853`：`/health` 正常，站点 manifest `44a16bd5…`，45 台设备；
  `8787` 目录为 42 restricted / 39 allowlist，Tab5/CoreS3/NanoC6 默认站点为 restricted。
- LAN 网关：`18787`、`8787`、`18788` 均返回 200，HTTPS 带
  `COOP: same-origin`、`COEP: require-corp`，站点文件与本地导出哈希一致，CA 校验通过。
- 运行进程的 `ps eww` 指向新发布目录，`8787` 与 `18853` 携带新的有序解析器覆盖。

## 7. 清理与剩余路径

- 删除代理侧构建工作树、ROM 暂存目录、候选 wasm 构建缓存、候选状态目录与下载的固件输入。
- 原始会话证据移入本地归档；发布目录保留 `candidate-check.json`、`release-manifest.json`、
  `verify-assets.py`、`cutover-launchd.py` 与 `backups/`。
- 上一发布 `b389de28…` 保留：它是本次发布的回滚目标；更早的发布目录没有被本次删除。

## 8. 回滚

在发布目录执行 `sh rollback-command.txt`。脚本加载 `backups/` 中三个启动器、
`launchctl` 重启并逐项校验；回滚目标仍带单一解析器热修复（仅 `dns.alidns.com`）。

## 9. NOT RUN

- 物理硬件、射频、功耗、声学、光学与电气行为。
- LAN 网关上的浏览器/WASM 来宾执行。
- 常驻服务上的实时云会话（由候选实例覆盖，避免在常驻服务占用租约）。
- NanoC6 Wi-Fi/BLE 共存夹具复跑（#458 为测试/文档变更，已有其独立评审证据）。
- M5TabOS/98TAB5 冷启动复跑（#455 为文档变更）。
- 三服务整体回滚演练：回滚路径在第一次切换失败时对 `18853` 真实执行并校验通过；成功切换后未再整体回滚，以避免二次中断。
