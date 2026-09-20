# OTA 中途复位定性 + 中台假成功修复 报告

## 背景

- 用户观察到：网页 OTA 经常失败，但"一直点恢复重试"最终 5 台都升级成功（其中一台重试 5 次）。
- 问题：每次 OTA 的流程/命令/URL/sha 完全一致，为什么结果不同？到底是哪里的问题？
- 约束：现场不方便手动线刷、也不方便接串口，只能用远程手段取证。

## 结论

- **复位类型**：`esp_reset_reason()` 报 `watchdog`（`ESP_RST_WDT`），即 **RTC 看门狗**复位。
  flash 擦写期间中断/cache 被关闭，任务看门狗（`CONFIG_ESP_TASK_WDT_TIMEOUT_S=5`，但 `PANIC` 未开启）
  与中断看门狗（`CONFIG_ESP_INT_WDT_TIMEOUT_MS=300`）都不会复位；唯一能打出来的是 bootloader 使能的
  RTC 看门狗（`CONFIG_BOOTLOADER_WDT_TIME_MS=9000`，且 `DISABLE_IN_USER_CODE` 未设置）。
- **间歇性来源**：卡死点落在 OTA 写 flash 的过程中（本次 3 台的最后进度分别是 10%/30%/40%），
  是否卡、卡在哪一字节取决于当时扇区的擦写时序 → 概率性失败，重试即可碰上一次顺利的。
- **不是**：供电/brownout（`brownout`/`power_glitch` 未出现）、panic（未出现 `panic`）、中台或网络
  （成功与失败都走同一份静态分发 URL，服务器侧只看到客户端中途断开 `BrokenPipe`）。

## 改动范围

### A. 中台：force 同版本重刷不再"按版本号假成功"（`d80a818`）

- `ota_rollout_nodes` 新增 `previous_fw`（迁移 + 派发时写入）。
- `confirm_ota_node()`：`previous_fw == target_version` 且设备未上报"镜像写入完成"时，
  判 `ota_unverified_reboot`（而不是 succeeded）；设备回执（状态 `rebooting`）仍然确认成功。
- `mark_ota_nodes_reset()`：同版本行报 `ota_unverified_reboot`；不同版本仍是
  `ota_node_reset` / `ota_node_rollback`（保持既有语义）。
- 注册/心跳事件额外记录 `reset_reason`、`running_partition`、`last_flash_op`。
- 服务版本 0.1.2 → 0.1.3。

### B. 固件：flash 面包屑 + running partition（`e2fa055`）

- `app_ota.c`：在 RTC 保留内存维护 `{step, offset, total, seq}`，在擦除、每次 4KB 写入、校验、
  `esp_ota_set_boot_partition`、调度重启前更新；panic/看门狗复位后仍保留，电源循环会清空（magic 最后写）。
- `app_center.c`：注册报文新增 `last_flash_op` 与 `running_partition`。
- `CMakeLists.txt`：`PROJECT_VER` 0.2.2 → 0.2.3。

## 执行与证据

- 复现实验：对 5 台 force 重刷 0.2.2（artifact 走本机静态服务，canary 1、concurrency 5）：
  2 台 100% 完成并带设备回执（`reset_reason=software`），3 台分别停在 10%/30%/40% 且无回执
  （`reset_reason=watchdog`），但中台当时全部记为 succeeded —— 即"假成功"。
- 历史批次：13:56–13:59 用 0.2.0/0.2.1 升级到 0.2.2 时，corep4 2 次、matrix 2 次、sticks3 4 次、
  unassigned 5 次才成功，成功率约 1/4，与"概率性卡死"一致。
- 验证：`py_compile` 通过、77 个单元测试通过、`node --check` 通过、`git diff --check` 通过；
  固件 `manage.sh build`（v5.5.4/esp32p4）成功，产物 version=0.2.3。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | PASS | 固件容器构建成功，app version=0.2.3 |
| flash | NOT RUN | 0.2.3 未烧录 |
| transport | PASS（历史） | 失败节点确实下载/写入到 10%~40% 才静默 |
| device_response | PASS | `reset_reason=watchdog` 由设备直接上报 |
| data_behavior | PASS | 单元测试覆盖同版本"未验证/已确认"两条路径 |
| review | PASS | 排除了供电、panic、中台与网络 |
| delivery | PASS | `d80a818`、`e2fa055` 直推内部 GitLab main |
| deployment | PASS | 中台 0.1.3 已部署；0.2.3 静态 artifact 已就绪 |

## 验证边界

- 卡死的**根因仍未定位**（只知道卡在 flash 擦写内、被 RTC 看门狗复位）：需要 0.2.3 的
  `last_flash_op` 在复现时给出具体步骤与偏移。
- 0.2.3 未烧录，面包屑/分区字段没有实机数据。
- 机群仍在 0.2.2；OTA 目前"可用但需重试"，本次未改变成功率。

## 风险与回滚

- 不可逆操作：无（未擦除、未改设备配置；OTA 只写非活动槽）。
- 回滚：反向应用 `patches/0001`（中台）后重启中台；固件不烧录则 0.2.3 不生效。
- 后续建议：用 0.2.3 做一次普通 OTA，若复现卡死即可拿到 `last_flash_op`，
  再针对该 flash 步骤做修复（例如分块喂狗、调整擦除策略、写前预擦）。

## 追加（follow-up）：面包屑定位 + HPM 缓解实验

- 面包屑（0.2.3 实机）：卡死发生在 `esp_ota_write`（`step=write`），两次 offset 不同
  （438272 / 1163264，均 4KB 对齐、非 64KB 边界），排除"单一坏扇区"；复位类型仍是 `watchdog`（RTC 看门狗）。
- 同期验证 A 修复：4 台由设备回执确认成功；2 台卡死分别判 `ota_node_reset`
  （0.2.2，无面包屑）与 `ota_unverified_reboot`（同版本 force 重刷，带 `last_flash_op`）。
- 缓解候选：`CONFIG_SPI_FLASH_HPM_DIS=y`（关闭 HPM 模式切换），并新增 `flash_id` 上报，
  便于与已知 flash 芯片问题对齐。0.2.4 已构建（1212880 B、SHA-256 `b74b5a5f…`），未烧录。
- 中台另修：被拒绝的 create 不再消耗一次性令牌（`527e2c8`，服务版本 0.1.4）。
- 验证边界：HPM 关闭的收益需要实机 A/B（装 0.2.4 → 再 force 重刷，比较卡死率）才能确认。

## 追加（follow-up）：自动重试

- 背景：单节点一次 OTA 的卡死概率约 40%~75%，0.2.3 升级时一台机器需要人工点 5 次恢复。
- 改动：rollout 增加 `max_attempts_per_node`（默认 3）；瞬时失败（`ota_node_reset`、
  `ota_unverified_reboot`、`ota_node_rollback`、`ota_node_timeout`）在次数未用尽时自动重排为
  `pending`，不触发 canary/阈值暂停；派发参数与事件带 `attempt` 序号。
- 验证：79 个单元测试通过；中台 0.1.5 已部署。实测上一条 paused rollout 的失败节点已被重排为 pending。
