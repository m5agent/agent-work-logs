# 评审报告：PR #458 NanoC6 Wi-Fi/BLE 共存 R1

## 背景

PR #458 为 RUNTIME-02 增加 ESP-IDF v5.5.5 `bleprph_wifi_coex` 夹具：来宾以
WPA2 STA 加入受限虚拟 AP，向 DHCP 宣告的网关发四次 ICMP，同时由虚拟 BLE
中心连接并读取静态特征。评审需确认判据不是硬编码、交错不是两段串行、
“无需新增模型”的结论成立，并在自有服务上复跑三会话。

## 判据核对

1. **地址来源**：`initial_lease()` 只接受同会话 pcap 中完整的
   DISCOVER/OFFER/REQUEST/ACK，读取 ACK 的分配地址与 option 3 首选 router；
   UART0 的 `got ip:` 必须等于 ACK 地址，ICMP 回包必须来自该 router，
   pcap 中两个方向各不少于回包数。代码中没有租约/网关常量。
2. **交错**：修正前的判据只要求“首次回包 < 连接 < 末次回包”，未约束断开
   位置，理论上可被提前断开绕过。评审提交 `e3fdf7a7` 要求
   `断开时间 > 末次回包时间`，并把 ICMP 接收数从“≥2”收紧为“=4”。
3. **协议并发证据**：来宾串口为单流，连接建立于 seq 1 与 seq 2 之间，
   seq 2–4 之后才出现中心 `reason=531` 断开；ATT Read/Response 在 2.36 秒
   （模拟时间）完成，位于 ICMP 1.80 秒与 2.80 秒之间。BLE 连接间隔 30 ms、
   supervision timeout 2 s，链路存活约 3.9 秒且跨越整个 ping 批，说明两路
   协议栈在来宾内持续同时工作，不是先后两段。
4. **负控**：no-BLE 会话保留 WPA2 与 4/4 ICMP，不产生观察端广播/连接；
   no-Wi-Fi 会话无 DHCP/ICMP，BLE 完成广播、连接、ATT `00` 与断开。
   三会话绑定同一镜像、ELF、运行时与 ROM。

## 探针与“无需新增模型”

- `0x600AF008/0x600AF018` 是 MODEM_LPCON 的共存时钟寄存器，模型为通用寄存器
  RAM；`0x600AF400–0x600AF4D8` 为 COEX 定时器组，模型同样是 RAM。
- `libcoexist.a`（C6，闭源）反汇编显示这些入口是位写/装载，没有状态位轮询或
  等待 grant 的循环；探针中仅 PHY modem 读（`phy_check_rx_sat` 100 次、
  `rate_to_index` 35 次）和模拟 I²C 校准 done 轮询（首启超时告警）形成长轮询。
- 源 8（COEX）与源 5/6/9/10 的矩阵映射只有启动清零，CPU IRQ 未观察到投递。
- 因此本夹具不依赖 COEX 模型即可完成协议收发，结论成立；它**不能**证明
  定时器到期、时片/优先级或冲突退避。backlog R2 已把这三项列为后续验证，
  状态页与缺口登记同样标注“待验证”，与证据一致。

## 构建复现

同一镜像的构建链：IDF `b774170ff4`、RISC-V GCC `esp-14.2.0_20260121`、
esptool 4.14.0、`CONFIG_APP_REPRODUCIBLE_BUILD=y`。首次用共享 IDF 树重建
得到不同 SHA，原因是该树 `v5.5.5-dirty`（C3 子模块本地状态）把版本串写入
镜像；改用该 commit 的洁净副本（`version.txt = v5.5.5`）后，合并镜像与 ELF
与记录值逐字节相同（diff 0），确认配方可复现，差异只来自错误的 SDK 状态。

## 执行

1. 自有工作树检出 PR head；自有 Device Service（独立端口/状态/token）串行
   复跑 coex / no-BLE / no-Wi-Fi。
2. 窄测试（pcap 15 项、docs 51 项）、四个生成器/契约检查、完整平台套件
   （Node 22，2690 项、11 skip）、Node contracts、`git diff --check`、
   `check_pr_scope`。
3. rebase 到最新 main（两次，期间 #455/#456/#457 合并），解决文档冲突并
   重新生成项目快照；CI 全部通过后以 merge commit 合并。

## 风险与未覆盖

- 模型没有 COEX 行为，任何“共存调度”回归在本夹具中不可见；R2 需要能观察
  窗口冲突与推迟的来宾场景。
- 物理 RF、共享 airtime、浏览器 WASM 未验证。
- 来宾打印 `chgp_cal no done!!!` 与 `Controller lib version mismatch!`，
  前者已由证据记录，后者在 2026-12-09/10 的 C6 BLE 证据中同样存在，属既有
  运行时告警而非本 PR 引入；两者都不阻断本夹具。
