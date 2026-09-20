# OTA 中途复位定性为 RTC 看门狗 + 中台同版本假成功修复

- 日期：`2026-09-20`
- 结果：`PASS`（诊断定性 + 两处代码修复 + 构建 + 部署；0.2.3 实机验证 `NOT RUN`）
- 工作类型：`service_debug` + `code_change`
- 问题来源：网页 OTA 反复失败，但"一直点恢复重试"最终 5 台都升级成功（其中一台重试 5 次），需要解释"流程一样为什么结果不同"
- 源码版本：`esp-flasher-by-esp32p4 @ 7a98b8d` → 提交 `d80a818`（中台）、`e2fa055`（固件）
- 环境：Apple Silicon macOS 工作站 + 控制面常驻服务（LaunchAgent）+ PoE P4 治具；节点标识已脱敏

## 结论

1. **失败不是供电、不是网络、也不是中台**：节点在 OTA 写 flash 的过程中卡死，中断/cache 被关闭，
   任务看门狗（5 s，PANIC 未开）与中断看门狗（300 ms）都打不出来，最后是 **RTC 看门狗（9 s，bootloader 使能且未在用户代码关闭）** 复位芯片，
   `reset_reason` 报 **`watchdog`（`ESP_RST_WDT`）**。
2. **"流程一样但结果不同"的机制**：卡不卡、卡在哪一字节取决于当时 flash 扇区的擦写时序，因此是概率性的——
   今天 5 台里 2 台干净成功、3 台中途被看门狗复位；13:56–13:59 那批的成功率也只有约 1/4（一台重试 5 次）。
3. **同时暴露一个中台缺陷（已修）**：force 重刷"同版本"时，设备本来就在目标版本，任何复位回来版本号都一样，
   中台按版本号确认就会**假成功**（本次 5/5 "成功"里 3 台其实是中途复位）。现在同版本重刷必须以**设备回执**为准，
   否则判 `ota_unverified_reboot`。
4. **为下一次卡死准备取证（0.2.3）**：固件在 RTC 保留内存里维护"flash 面包屑"（步骤/偏移/总长/序号），
   在擦除、每次 4KB 写入、校验、set_boot_partition、调度重启前更新；复位后注册报文会带上
   `last_flash_op` 与 `running_partition`，中台事件里可直接看到"卡在哪一步、哪个偏移"。

## 关键证据

- 复位原因与假成功：`evidence/reset-reason-evidence.txt`（force 重刷 5 台的逐台对照）
- 中台：77 个单元测试通过（新增 3 个回归用例）；`evidence/center-server-tests.txt`
- 固件：`v5.5.4 / esp32p4` 构建成功，`ESP32-P4-Flasher.bin` 1212752 B、
  SHA-256 `a2056ef4714d66612be6d8d1ea8c6776bed93c1ad0f2f001076a6b58c190fd48`，app 版本 `0.2.3`；
  `evidence/firmware-build.txt`
- 部署：中台重启后 `/health` `version=0.1.3`；0.2.3 静态 artifact `fw-8ea9234af5f64f46` 已就绪；`evidence/deployment.txt`

## 文件

- `report.md` / `run.json`
- `evidence/`：复位原因表、测试、构建、部署
- `patches/0001-center-unverified-reboot.patch`：中台同版本重刷判定（base `7a98b8d`）
- `patches/0002-firmware-flash-breadcrumb.patch`：固件 flash 面包屑（base `7a98b8d`）

## 未覆盖项

- 0.2.3 未烧录：面包屑与 `running_partition` 的实际输出未验证（下一次卡死时才有数据）。
- **卡死的根因仍未定位**：目前只知道"卡在 flash 擦写内、被 RTC 看门狗复位"；
  具体步骤/偏移要等 0.2.3 装上后再复现一次。
- 机群现在全在 0.2.2，OTA 可用但需要重试（本次未改变这一点）。

## 追加（follow-up）：面包屑定位到 write 步骤 + 0.2.4 关闭 HPM

- 0.2.3 装上后做 force 重刷，拿到两条面包屑：`step=write`，offset 分别 **438272（36%）** 与
  **1163264（96%）**，两次不同 → 写 flash 路径的通用卡死（不是固定坏扇区），`reset_reason=watchdog`。
- 对照：干净完成那次面包屑停在 `step=reboot, offset=total`，机制正常。
- 可疑配置：构建期 HPM 处于 IDF 的 `CONFIG_SPI_FLASH_HPM_AUTO=y`（Kconfig 标注
  "Auto (Not recommended)"）。0.2.4 改为 `CONFIG_SPI_FLASH_HPM_DIS=y`，并新增 `flash_id` 上报。
- 另修一个中台缺陷（`527e2c8`）：被拒绝的 OTA create（如 `ota_rollout_overlap`）不再消耗一次性令牌。
- 证据：`evidence/flash-breadcrumb-evidence.txt`、`evidence/firmware-0.2.4-build.txt`；
  patch：`0003-center-token-not-burned.patch`、`0004-firmware-hpm-off.patch`。

## 追加（follow-up）：中台自动重试（0.1.5）

- 用户此前需要"一直点恢复重试"，现改为 rollout 内部自动重试：`max_attempts_per_node`
  （默认 3）内，瞬时失败（复位/未验证/回滚/超时）自动重排，用尽才判失败并暂停。
- 证据：`evidence/auto-retry.txt`；patch：`0005-center-ota-auto-retry.patch`；提交 `1238df9`。

## 追加（follow-up）：重试预算 + canary 门控（0.1.6）

- matrix 连续 6 次写 flash 卡死（偏移 8%~56%），作为 canary 把其余 4 台一直挡在 pending。
- 0.1.6：`resume` 重置 `attempts`（恢复一次 = 一份完整预算）；`max_attempts_per_node` 默认 3→5；
  API/UI 暴露该字段。
- 建议实验：新 rollout 只选另外 4 台、canary 数量填 4（不受门控），每台自动重试 5 次。
- 证据：`evidence/attempt-budget-and-canary-gate.txt`；patch：`0006-center-attempt-budget.patch`；提交 `4ac3d57`。

## 追加（follow-up）：A/B 结论 + 0.2.5（40 MHz）

- **HPM 不是元凶**：五台在 0.2.4（HPM 确认已关闭）上做 force 重刷，仍出现 8 次 `write` 卡死
  （偏移 128K~815K），全部 `reset_reason=watchdog`。
- **但自动重试让 rollout 全自动完成**：`succeeded 5/5`，每台 1~4 次尝试，零人工点击 ——
  "OTA 要一直手点恢复"的问题已解决。
- 下一组候选：0.2.5（flash 80MHz → 40MHz），已构建并上传 artifact `fw-7583fe4f3c664590`。
- 证据：`evidence/ab-hpm-disabled-still-stalls.txt`、`evidence/firmware-0.2.5-build.txt`；
  patch：`0007-firmware-flash-40mhz.patch`；提交 `71ddbb6`。

## 追加（follow-up）：40 MHz A/B 失败 → 0.2.6 回退 80 MHz

- 40 MHz 下 canary（matrix）**5/5 全部卡死**，偏移集中在 667648~794624（镜像 55%~65%）；
  对比 80 MHz + HPM 关闭那轮 13 次下发 / 8 次卡死、偏移散布 128K~815K → **40 MHz 没有帮助，反而更差**。
- 0.2.6：频率回退 80 MHz（HPM 保持关闭）+ `flash_id_error` 上报（解释 `esp_flash_read_id()` 失败）。
  artifact `fw-cefb57e3d11e40da`，提交 `e77a55f`。
- 排除清单更新：供电、panic、中台、网络、分发、HPM、flash 频率均已排除；
  操作层面由中台自动重试兜住（多轮 rollout 全自动完成）。
- 证据：`evidence/ab-flash-40mhz-worse.txt`、`evidence/firmware-0.2.6-build.txt`；
  patch：`0008-firmware-flash-80mhz-restore.patch`。

## 追加（follow-up）：自查官方资料 → XMC XM25UH128 + 0.2.7

- 用 M5Stack 官方知识库查到 Unit PoE-P4（U213）原理图：自身 flash 是 **XMC XM25UH128BHQIGT（16MB）**；
  IDF 针对 XMC 的稳定性选项（欠压复位补丁、vendor 支持、auto-suspend 关闭）**本项目已全部处于正确状态**。
- IDF 关于 `SPI_FLASH_BROWNOUT_RESET` 的原文确认：擦写期间欠压会导致 flash 操作异常，官方内置补救；
  这与"只有写 flash 会偶发卡死、无 brownout 复位码"的观测一致 → 剩下的是板级/芯片级问题（需要示波器测 flash VCC）。
- 0.2.7：80MHz 回退 + 上报 `flash_chip_id` / `flash_uid`（确认型号与批次），artifact `fw-c1ce1d5bab5d4d88`，提交 `201ea24`。
- 证据：`evidence/hardware-and-xmc-findings.txt`、`evidence/firmware-0.2.7-build.txt`；patch `0009-firmware-flash-identity.patch`。

## 追加（follow-up）：推翻上一条"只能靠示波器"的结论 → 0.2.8 改回 flash 取指

- **更正**：上一条写"剩下的是板级/芯片级问题，需要示波器测 flash VCC"下得太早。
  解析构建产物后发现问题在我们的工程配置里，不需要外部测量。
- **镜像段布局（关键证据）**：0.2.7 及以前 `CONFIG_SPIRAM_XIP_FROM_PSRAM=y`，1.21 MB 镜像里
  **1.07 MB（396 KiB + 678 KiB）落在 `extern_ram_seg`(0x48000000) 即 PSRAM**，也就是应用主体
  从 PSRAM 取指执行；`esp_ota_write` 关 cache 的窗口内无法再从 PSRAM 取指 → 中断/cache 关闭、
  看门狗打不出 → RTC 看门狗 9 s 复位、面包屑停在 `write`。0.2.8 全部回到 `irom_seg`(0x40000020)
  flash 取指映射 + 内部 SRAM。
- **偏移分布支持这一点**：43 次卡死里 13 次落在同一个 64 KiB 块 `0xA0000-0xAFFFF`（占镜像 5.4%），
  跨台跨版本重复 → 与"具体镜像数据/擦除窗口"相关，而不是某台设备的固定坏块。
- **顺带排掉第二个取指隐患**：`CONFIG_ETH_IRAM_OPTIMIZATION` 一直是关闭（IDF 原文：关闭时
  RX/TX 相关函数全部放 FLASH），而 OTA 下载全程让以太网 MAC 保持收发；0.2.8 打开该选项。
- **新增远程自检 `flash_soak`**：往非活动 OTA 分区尾部 512 KiB 写 4 KiB 块（不经过下载循环），
  返回 `erase_ms/total_ms/avg_write_ms/max_write_ms/slow_writes`，可反复运行、不消耗 OTA 令牌，
  用来把"flash 写本身不稳"和"网络/中断路径引发"彻底分开。
- 产物：0.2.8 `ESP32-P4-Flasher-0.2.8-static.bin`，1210176 B，
  SHA-256 `12a7a5c7844030223fd8f55abbfe28313f5684394b3b8fdd5a2583eba64d5fd9`，
  artifact `fw-4cf10e5b8e67406b`；提交 `5c5071e`。
- 证据：`evidence/psram-xip-evidence.txt`；patch：`0010-firmware-no-xip-from-psram.patch`。

## 未覆盖项（截至本条）

- 0.2.8 **尚未烧录**：机群仍为 0.2.6，卡死是否随 XIP-from-PSRAM 消失需要一次真实 OTA 才能确认。
- 因此本条的定性为 `REVIEW`：机制与观测高度吻合，但在实机上复现/消除前不宣称根因已闭环。
- 若 0.2.8 仍偶发卡死，下一步用 `flash_soak` 在"机架供电不变、无下载流量"和"高流量"两种条件下取对比数据，
  再决定是否往板级（PoE 6 W 共享 5V / 3V3 去耦）方向排查。

## 追加（follow-up）：0.2.8 部署完成 + 写 flash 基线全绿

- 0.2.8 rollout `rollout-fd428fcfb75540db`：`completed`，**5/5 成功**，零人工干预。
  两台的卡死（92.7%、28.8%）发生在旧固件 0.2.6 上，符合预期，由中台自动重试消化。
- 新固件下的 `flash_soak` 基线：**30/30 次全干净**（串行 15 次 + 五台同时擦写 15 次，
  合计约 15.4 MB 写入），平均单块写 7 ms、最大 20 ms、慢写 0 次；并发与串行无差异。
- 该基线把"flash 写本身/共享 PoE 供电"与"下载期间的取指路径"区分开，结果支持后者。
- 顺带修一处取证缺口：中台 `NodeRegisterRequest` 会丢弃未声明字段，导致注册报文里的
  `flash_chip_id`/`flash_uid` 从未落库；0.2.9 改为在心跳 `health` 中上报。
- 证据：`evidence/post-fix-validation.txt`；提交 `4edd8c3`（0.2.9）。

## 未覆盖项（更新）

- **0.2.9 完整 OTA 尚未执行**：端到端证据（固定固件写满 1.21 MB、零卡死）仍需一次 rollout。
  在此之前成功率层面的结论标记为 `REVIEW`。
- 各台 flash 型号/唯一 ID 待 0.2.9 心跳上报后补录。

## 追加（follow-up）：0.2.9 端到端 OTA 验证通过（零卡死）

- rollout `rollout-3a72d5bbd0954eaa`（0.2.8 → 0.2.9，5 台，canary 1，concurrency 5，force=false）：
  `completed`，**5/5 成功且每台 attempts=1**，全机群总尝试 5 次，约 60 s 完成，
  窗口内 `reset_reason=watchdog` 计数为 **0**，五台面包屑均为 `reboot @ total`（正常完成）。
- 对照修复前：同规模 rollout 累计 43 次 `write` 卡死、每台需 1–5 次尝试；现在首次即成功。
- 同时拿到五台 flash 身份：JEDEC/`flash_chip_id` 全为 `0x464018`（XMC 16 MB 系列），
  唯一 ID 各不相同 → 同型号不同个体。
- **更正**：此前"`esp_flash_read_id()` 不可用"的结论不成立——中台会丢弃注册报文里
  未声明字段，`flash_id*` 从未落库，看起来才像空值；改随心跳上报后 RDID 正常返回。
- 结果：本条主体结论从 `REVIEW` 升级为 `PASS`（卡死机制定位 + 修复 + 端到端实机验证）；
  剩余限制见下文。
- 证据：`evidence/end-to-end-verification.txt`。

## 剩余限制

- 修复前没有 `flash_soak` 对照（命令在升级后才上线），soak 只证明新固件写路径干净；
  因果结论主要依赖镜像段布局证据 + 完整 OTA 的前后对照。
- 完整 OTA 只有 1 个数据点（5 台各 1 次）。若要更高置信度可再跑一次（例如 0.2.9 → 0.2.8 回滚，
  再回 0.2.9），每次需要一份新的一次性授权。
- 机群当前统一为 0.2.9（等同 0.2.8 的修复配置 + 版本号 + 心跳 flash 身份）。

## 收尾：停用临时分发服务 + 经验固化

- 临时 OTA 静态分发 LaunchAgent 已停用：`launchctl bootout` 成功，plist 移出
  `~/Library/LaunchAgents/` 防止自启，8099 无监听、端点不可达；**固件 bin 未删除**，
  保留在暂存目录由用户自行上传。中台 `/health` 正常（0.1.6）。
- 副作用：此前登记 artifact 的下载 URL 指向该端点，已不可达；后续发布按经验文档第五节，
  把 artifact 交给中台自身存储分发。
- 经验固化：新增 `docs/P4_OTA_FIELD_NOTES.md`（提交 `e30c098`）并交叉引用 README 与
  有线迁移文档，内容包括强制配置、构建期检查（含"未跟踪 sdkconfig 会覆盖 defaults"与
  "必须解析镜像段地址"）、发布验证判据、证伪清单与观测工具丢字段的教训。
- 固件仓库 `main` 直推：`5c5071e`、`4edd8c3`、`e30c098`。
- 证据：`evidence/cleanup-and-lessons.txt`。
