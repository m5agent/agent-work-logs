# StopWatch 复位修复独立复审

## 背景

平台 PR #450 把 StopWatch Demo Plus V0.6-OPT 的原始门户与保存重启接到 esp32sim。
先前复审在 base `8c0f0431…` 上得到保存重启 0/2：一次服务 reset 后，来宾在 STA
连接路径打印 `A stack overflow in task sys_evt has been detected.`，再以
`RTC_SW_CPU_RST` 自启。修复在 fork PR #56：S3 的主机 `RST_POWERON` 按断电清
SRAM/PSRAM/RTC 域；中继 AP 跨来宾重启只保留配置，丢弃旧 station 关联和队列。

## 复审发现

- `esp32s3/src/soc.rs:239`：`cold = take(power_on_reset) || cause == RST_POWERON`；
  断电分支清 `sram/psram/rtc_fast/rtc_slow`，跳过 `retain_rtc`。CPU-only 复位提前
  返回，软件/看门狗复位语义未变；经典 ESP32、C6、P4 未改。
- `esp-soc/src/wifi.rs:304`：`VirtualAp::surviving_reboot` 保留 `cfg`，清
  `state/sta/aid/queue/seq/pn/wpa.state`；`esp-soc/src/wifi.rs:652` 在每个 AP 上调用。
  `aps[0].fixture` 保留，relay 路由不受影响。
- `cli/tests/ethernet.rs:175,218`：两处旧测试假定重启后 station 仍关联。复审改为
  断言 AP 配置/网络保留、旧关联丢弃、重新认证前数据不转发；fork gate 由失败转通过。
- `platform/tools/device_service.py:12817`：StopWatch reset 在同会话暂停旧 peer、
  记录抓包偏移、发送 reset、再以第二代 peer 等待 saved-STA DHCP/ARP。
- `platform/tools/device_service_esp32sim.py:612`：按 guest STA MAC 推导
  `M5StopWatch-` setup SSID，绑定私有 socketpair 的 portal station。
- 门禁 `tests/network/stopwatch_provisioning/verify_reconnect.py` 对完整 USB/UART
  串口拒绝栈溢出、panic、额外 reset 和跨会话证据；不重试。

## 冷启动判定

同一平台、同一原版镜像、同一受控服务，串行 15 次：

| 运行时 | 通过 | 起跑 1 分钟负载 | 单轮 | 复位横幅 |
| --- | ---: | --- | --- | --- |
| base `8c0f0431…` | 15/15 | 3.50–4.87 | 16.55–17.71 s | 各一次 `POWERON` |
| head `92fc06f5…` | 15/15 | 3.40–4.49 | 16.59–17.73 s | 各一次 `POWERON` |

加上实现者钉住 head 的 1 次失败（`Found AP` 后 15917 ms 栈溢出并进入
`RTC_SW_CPU_RST` 重试循环），head 合计 18/19。冷启动不执行主机 `RST_POWERON`，
本次复位域/中继代码不在该路径上，两次运行率无可测差异。失败轮的门户 DHCP 比通过
轮晚约 0.8 s，符合主机线程按 wall clock 送达中继帧的路径。现有证据只能确认
`sys_evt` 栈（2816 字节）余量约 24 字节、失败取决于中断落点；模拟器不注入额外来宾
调用帧，但中继帧到达时刻不是周期精确。未取得真机数据，不把该比例归给 silicon 或
纯固件。该失败保留，不通过重试转为 PASS。

## 其他复位路径

- CoreS3：warm-reboot 固件跑完 7 种触发 × 2 次（14 次复位）全矩阵 PASS，raw cause
  `[1,12,12,3,3,7,7,12,12,12,12,9,9,16,16]`。随后主机 reset，下一启
  `WARM_BOOT count=0 raw=1 store=0`，RTC_NOINIT 清除。
- Nesso N1（C6）：同一固件跑完矩阵后主机 reset，下一启 `count=14 raw=1`，
  RTC_NOINIT 保留。C6 的 `reboot` 未按断电处理，登记 RUNTIME-13；本 PR 未改，
  不是回归。
- 软件/看门狗复位仍保留 RTC/SRAM；API-01 矩阵通过。

## 合并与重钉

fork PR #56 先变基到 `c0c305c5`（#55），补两处 relay 测试，head `1184325c`；本地
gate：native/wasm clippy `-D warnings` 通过，`cargo test --release --workspace
--no-fail-fast -- --include-ignored --skip external_` 162 个 test binary、0 失败。
以 merge commit 合并为 `7d29ed94…`，打 annotated tag
`m5-milestone-stopwatch-reset-20261210` 并推送。

平台 PR #450 变基到 `241cb863`（#449），解决锁文件、文档与 API 审计哈希冲突；重钉
到 `7d29ed94…`。合并构建 `ae0f1c3d…` 上冷启动 5/5、保存重启 5/5；显式 restricted
UIFlow2（#449 后裸默认为 allowlist）StopWatch/CoreS3 各 1/1。平台 2682 项通过
（11 skipped，CI 资产视图、Node 20.20.2），四个 validator、Node contracts、
`git diff --check` 与 PR scope 通过。PR #450 以 merge commit `762f863c…` 合并。

## 边界与回滚

NOT RUN：物理 StopWatch/RF、WPA2/外网、浏览器 WASM、managed Reviewer、live 部署。
回滚：fork 回到 `c0c305c5`，平台锁回到同提交；不改来宾镜像或栈大小。物理复位
时序、PSRAM 电气保持和 C6/P4 断电域需独立验收。
