# 独立评审与合并：NanoC6 Wi-Fi/BLE 共存 R1（PR #458）

- 日期 `2026-12-11`
- 对象 `m5stack-esp-emulator` PR #458，NanoC6 ESP-IDF v5.5.5 Wi-Fi/BLE 共存夹具与证据
- 验证方式 virtual-device validation：自有 Device Service 三会话复跑、clean-SDK 复现构建、平台测试与 CI
- 结果 **PASS，已合并**，merge commit `2160b3ba`
- 边界 物理 RF、共享 airtime、浏览器 WASM 为 `NOT RUN`；CLI MMIO 探针未复跑，按原始摘要与共存库反汇编核验

## 结论

夹具判据读取**同一会话 pcap 的 DHCP ACK**（地址与 option 3 router），
不硬编码租约或网关；UART0 打印的租约必须与 ACK 一致，ICMP 四包必须来自
该网关，且 pcap 双向各有四包。交错判据要求首个回包之后建立 BLE 链路、
末个回包之后才收到中心发起的 `reason=531` 断开。

评审补强了两处门槛：ICMP 由“至少 2 包”收紧为全部 4 包，交错判据加入
“断开必须晚于末个回包”。补强后三会话在自有服务上全部 PASS。

## 探针结论判断

“本夹具的协议收发无需新增模型”**成立，但仅限协议级并发**。评审核对：

- 原始探针显示共存命名函数对 `0x600AF400–0x600AF4D8` 只做装载/使能/读改写，
  无状态位轮询；`0x600AF008` 的 32 次读均为 `0x314`（时钟选择换算）。
- 对 Espressif `libcoexist.a`（C6）反汇编：`coex_hw_timer_enable/disable`
  为普通位写，`coex_hw_timer_set/tick_get` 无等待循环，未见 grant/expiry 轮询。
- 因而 COEX 定时器在模型中是普通 RAM，既不计数也不投递源 8 中断；本夹具
  两路协议仍能完成，是因为模型的两个 MAC 数据面互不竞争。
- 夹具证明的是**同一来宾内两路协议栈同时在线并实际收发**；不证明 airtime
  仲裁、时片到期或冲突退避。平台文档与 backlog R2 的表述与之一致。

## 证据

- [评审与复验报告](report.md) · [机器记录](run.json) · [复验摘要](evidence/verification.json)
- 平台证据（已合并）：`docs/evidence/2026-12-11-c6-wifi-ble-coex/`
- 复现构建：ESP-IDF `b774170ff46c393eeb5e495ea37936038d3f4f4f` + RISC-V GCC
  `esp-14.2.0_20260121`，产物与记录镜像**逐字节一致**（0 差异）。
- 合并后 main：`2160b3baf76438958b6ade5c70d82374a557314c`

## 遗留

- `NOT RUN`：物理 RF、共享 airtime、浏览器 WASM、CLI MMIO 探针复跑。
- 两个评审工作树已删除；自有 Device Service 已停止；原始会话 ZIP 未提交（
  派生摘要保留在本记录，原始材料在实施者的本地归档）。
