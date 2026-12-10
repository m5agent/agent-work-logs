# ESP32-C6 复位域修复独立复审与合并

执行日期 2026-12-10，时区 UTC+08:00。被审对象为 fork PR
[m5agent/esp32sim#57](https://github.com/m5agent/esp32sim/pull/57)（head
`0d4c09a9…`，base `m5/main 7d29ed94…`）与平台 PR
[m5agent/m5stack-esp-emulator#451](https://github.com/m5agent/m5stack-esp-emulator/pull/451)
（head `6a049e09…`，base `762f863c…`）。复审者未参与实现，使用自己的 worktree、
独立构建的运行时与独立 Device Service 实例（端口 19261/19262）复测。

## 结论

两个 PR 与 C6 TRM §8.1（Version 1.2，Table 8.1-1）和 ESP-IDF v5.5.5
`esp_system/port/soc/esp32c6/system_internal.c` 的复位路径一致，未发现阻断问题。
RUNTIME-12 的 C6 软复位后重关联、RUNTIME-13 的 C6 主机断电域均在本机独立复现并修复；
Tab5 的 C6 ESP-Hosted sidecar Wi-Fi 正常。以 merge commit 合并 fork #57 并打
`m5-milestone-c6-reset-20261210` 标签，平台 #451 重钉到该合并提交后合并。

## 代码对照

- `esp32c6/src/periph.rs:665-676`：`MODEM_RST_CONF`（`0x600a9810`）的
  `RST_WIFIBB`（bit 8）、`RST_WIFIMAC`（bit 10）、`RST_BTMAC_APB`/`RST_BTMAC`
  （bit 15/16）由**来宾自己的寄存器写**触发，不是宿主猜测复位。ESP-IDF v5.5.5
  `modem_syscon_ll_reset_all()` 写 `0xffffffff` 再写 0，正是这两次写。`RST_WIFIMAC`
  清 MAC 寄存器、DMA 游标、事件（IRQ 源）和旧关联，与硬件 MAC 复位域一致；宿主观测
  计数沿用 `surviving_mac_reset()` 保留（`esp-soc/src/wifi.rs:691-700`），不进入来宾可见状态。
- `esp32c6/src/soc.rs:152-190`：`cold = cause == RST_POWERON` 时清 HP SRAM（`bus.rs:131-135`
  同时清 LP SRAM 并失效解码页版本）；热复位不经过该分支。对照 TRM 表：0x01 Chip Reset
  才丢内部存储；0x03（Software system）、0x07/0x08/0x09（MWDT/RWDT core）都是 Core
  Reset，保留 LP；0x10（RWDT system）是 System Reset，清 LP 外设。代码用
  `!cold && cause != RST_RTCWDT_RTC(0x10)` 保留 LP 寄存器和看门狗，逐项吻合。
  来宾复位矩阵实测佐证：cause 9 后 STORE7 仍为 `0x17a5c0dc`，cause 16 后为 0。
- 保留的 `RST_RTCWDT_SYS`/`RST_RTCWDT_RTC` 常量名沿用 S3 命名，与 C6 TRM 的
  “core/system” 用词不一致，但取值与行为正确；仅提示，不改动（改动会改变已复测的 head）。

## 复审发现（均为非阻断）

1. `RST_ZBMAC`（bit 24）、`RST_FE`（bit 14）、`RST_BTBB`（17/18）、`RST_ETM`
   （22）在同一 `0xffffffff` 写入中未被建模；紧随其后的 CPU-only 复位也不重建外设，
   因此 802.15.4 MAC 与前端状态跨重启保留。这是既有缺口，本 PR 未声称覆盖；Zigbee
   重加入用例仍通过，但该实现比硬件“宽松”，建议后续在 gap register 记为残余项。
2. C6 在**置位**写时执行复位，C3 模型（`esp32c3/src/periph.rs:257`、`reset_mac`）在
   **清除**写时执行。IDF 的置位/清零相邻执行，来宾不可观测差异；若固件长期保持该位，
   模型会提前放行。可接受，已在报告标注。
3. Tab5 会话启动即出现 `[emu] cloud egress revoked: executable_flash_modified`。日志来自
   P4 进程，属于 P4/固件启动期对可执行 Flash 的写（`flash_watch` 在
   `cli/src/lib.rs:568-574` 绑定到 P4 与 C6 的共享 grant），与本 PR 的 C6 复位域无关；
   Tab5 的 Wi-Fi（经 C6 sidecar）本身取得租约。基线运行时的 A/B 未做（NOT RUN）。
4. 平台证据摘要中 Tab5 会话缺失（只有 NanoC6/Nesso N1），与 PR 描述一致（该会话不在
   本轮声明范围）；文档的 partial 表述准确。

## 文档核对

- backlog/snapshot/workstreams 将 RUNTIME-12 记为“部分完成（重关联及 DHCP 已验证）”、
  RUNTIME-13 记为“部分完成（S3、C6）”，与证据一致；gap register 保留基线 FAIL 描述
  （75 个 probe request、0 个 station RX、无第二轮 auth/DHCP），P4/classic 仍待补。
- validation-ledger 新增条目绑定运行时、ROM、镜像与 ZIP 哈希，声明 virtual-device
  validation 与物理硬件 NOT RUN。
- `docs/evidence/2026-12-10-c6-reset-domains/summary.json` 无主机地址、MAC、会话 ID；
  保留 `20020005` CONNACK 与协议计数，脱敏声明与实际一致。

## 独立复测（同一源码）

运行时由平台 `scripts/bootstrap-esp32sim-runtime.py` 从合并提交
`380d20b2…`（树与 `0d4c09a9…` 相同）构建，二进制
`736bc17d48bfcd4fd7e05ddadabee450ed17cf0e3ae704deb9093b1d91516d92`（临时构建目录会写入
panic 位置，故与实现者的 `32783a5c…` 不同），service patch
`61b52cbb…`，ROM 摘要与锁定值一致。

| 检查 | 结果 |
| --- | --- |
| fork `cargo test --locked --release --workspace -- --include-ignored --skip external_` | 162 个 test binary，`2325` 通过，0 失败 |
| fork clippy native / wasm32 `-D warnings` | 均通过 |
| 平台 unittest（Python 3.12.14，Node 20.20.2） | `2682` 项通过，`11` 跳过 |
| Node contracts / 四个 validator / snapshot / docs contracts(51) | 通过 |
| `git diff --check` / `check_pr_scope.py` | 通过（新证据 12327 字节） |

| 固件 | 会话要点 |
| --- | --- |
| NanoC6 UIFlow2 v2.5.5 `7f702627…` | `rst:0x1` 冷启 `REVIEW_BEFORE_WIFI True 10.0.2.15`、`REVIEW_BEFORE_MQTT 20020005`；`machine.reset()` 后 `rst:0xc (SW_CPU)`，`REVIEW_AFTER_WIFI True 10.0.2.15`、`REVIEW_AFTER_MQTT 20020005`；`reset_count=1`，云出站前后 `granted` |
| Nesso N1 UIFlow2 v2.5.5 `2c97d2af…` | 冷启关联、租约与匿名 CONNACK `20020005` |
| Tab5 UIFlow2 v2.5.5 `979fb10c…` | C6 sidecar Wi-Fi `REVIEW_BEFORE_WIFI True 10.0.2.15` |
| warm-reboot Nesso N1 `7a2295b3…` | 14 次热复位 PASS，rom causes `[1,12,12,3,3,7,7,12,12,12,12,9,9,16,16]`，主机复电首启 `WARM_BOOT count=0 raw=1 idf=1 store=00000000` |
| warm-reboot CoreS3 `313390c6…` | 同上，14 次热复位与断电首启 `count=0` |
| NanoC6 Zigbee `fb98b1a9…`/`a736daf2…` | 配对 PASS；light 在 9.475 s 重启后重新加入，IEEE 地址前后一致 |
| NanoC6 BLE `f862f4a3…` | 加密 ATT `Hello World says Neil`、MIC 校验通过；错配 LTK 被拒（`reason=573`） |
| StopWatch `606aac78…` | 保存重启 PASS：官方 `verify_reconnect.py` 输出 “one Device Service reset, one guest POWERON, saved STA IP and no guest fault” |

## 合并

- fork #57 以 merge commit `380d20b2…`（“Merge pull request #57 from
  m5agent/t3/c6-reset-runtime”）合并，annotated tag
  `m5-milestone-c6-reset-20261210`（tag object `683f2aca…`）已推送。
- 平台 #451 追加 `90b70477…` 把 runtime lock 重钉到 `380d20b2…`，四个 CI 检查通过后
  以 merge commit `037b1dd6…` 合并（树与 `90b70477…` 相同）。

## 边界与回滚

NOT RUN：物理硬件与 RF、带鉴权的 UIFlow 云应用会话、P4/classic 主机断电域、fork 的
wasm build/smoke（本轮按任务只跑 cargo test 与 clippy）、Tab5 撤销基线的 A/B。
回滚：平台锁回到 `0d4c09a9…` 或上一运行时并重建；fork 回退到 `7d29ed94…`；来宾镜像与
NVS 不变。
