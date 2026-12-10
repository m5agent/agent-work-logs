# 报告：Tab5 Device Service 只读 USB 磁盘镜像插拔的独立评审与合并

## 背景与目标

分叉 PR [esp32sim#61](https://github.com/m5agent/esp32sim/pull/61) 把 `usb-msc`
从脚本/CLI 层接到设备服务私有控制流；平台 PR
[m5stack-esp-emulator#457](https://github.com/m5agent/m5stack-esp-emulator/pull/457)
新增会话参数 `usb_msc_image_artifact_id` 与 `/input` 的 `usb-msc`
`attach`/`detach`。目标：在不伪造宿主数据的前提下，让原生 Tab5 会话通过模拟
DWC2 主机通道挂载一段只读原始磁盘镜像。

评审者没有参与实现，按“独立复跑后再合并”的口径执行；合并只做评审确认的
必要修正（rebase 冲突、锁重钉、证据补充），不改实现逻辑。

## 静态评审

### 运行时

- `esp-soc/src/machine/web.rs:555` 新增 `("usb-msc", [] | ["fs"])` 转发到
  `board_command`，与 `docs/boards.md:287` 已有的脚本动词一致；`--usb-msc-image`
  由 CLI 读入（`cli/src/lib.rs:995`），`Dwc2::set_msc_image`
  （`esp-periph/src/usb_otg.rs:293`）拒绝空镜像与非 512 整倍数。
- 数据面：`esp-periph/src/usb_otg/host.rs:130-179` 从 guest QTD 指向的 DMA
  缓冲取 CBW、写回 READ(10) 数据，`host_msc.rs` 只解析 BOT/SCSI，没有宿主侧
  伪造读数。
- 只读：镜像存为 `Arc<[u8]>`，模型没有写路径；`MODE SENSE(6)` 回 `0x80`
  （`host_msc.rs:47`）。
- 边界一：`host_msc.rs:59-62` 对 `WRITE(6)/WRITE(10)` 先置 `(5,0x20)`，随后
  `!input && want != 0` 覆盖为 `(7,0x27)` 并 `Err(STALL)`，合法 CBW 被整包
  stall，guest 得不到失败 CSW 和 `REQUEST SENSE`。BOT 1.0 §5.3.2 要求返回
  失败 CSW 再由 sense 报告 DATA PROTECT。既有模型行为，本 PR 未改动；实测
  guest 收到 `USB transfer status 4` 后仍可正常拔盘和再挂载，会话不受影响。
- 边界二：`usb_otg.rs:301-305` 与 `host.rs:44-50` 在端口已占用时直接替换
  `host.device`，不产生拔除事件；重复 `detach` 返回成功。与既有 `usb-hid`
  语义一致，文档只建议“切换前先拔除”。

### 平台

- 创建参数只接受 SHA-256（`device_service.py:14589`），镜像 1..64 MiB 且
  512 对齐（`:14801`），非 Tab5/native 或运行时未声明 `tab5-usb-msc` 时 409
  （`:14653`、`:14700`）；镜像进入 `source_artifacts`（`:15406`），会话存续期间
  不被 GC 回收。
- 未绑定镜像的 `usb-msc` 输入在 `:12263` 返回 409 `unsupported_input`；
  `detach` 复用既有 `usb-unplug`，运行时 `ok:false` 被转成 409
  `runtime_input_rejected`。
- 宿主路径只进入运行时命令行与日志（`device_service_esp32sim.py:670`），
  会话快照/历史只回传 artifact ID。artifact 是服务级共享资源（与摄像头/麦克风
  夹具相同，本服务不按客户端划分所有权）。
- 目录契约：`usb-host-p4-dwc` 升为 `simulated`，带 data_plane、三条 injection、
  `tested_devices: ["tab5"]`、外部用例 `tab5-usb-msc-device-service` 与
  `case_models`，并从 Tab5 的 incomplete allowlist 移除；corep4x 仍为
  `planned` 且保留 blocker。
- 文档：API 段、OpenAPI（创建字段、会话字段、输入 oneOf）、审计清单条目与
  `contract_sha256`、台账/状态/backlog/gap register 与实现一致。

## 复跑

隔离实例，运行时按平台锁与 `scripts/esp32sim-service-control.patch` 重建，
`--debug usb_otg` 采集 DWC2。分叉合并提交 `a9ba0e38`（树与候选 `ac8566ec`
相同）上重跑：

- MSC 探针 `PASS`：`MSC_ENUMERATED`、`MSC_READ_SECTOR_4_OK`、`MSC_REMOVED`；
  LBA 4 的 512 字节与上传镜像逐字节相等；`ep=2 out 31/31`、`ep=1 in 512/512`、
  `ep=1 in 13/512`；`purge=0` 后 `stopped`、Flash 与租约已释放。
- 写命令探针：`WRITE(10)` 得到 USB STALL（status 4），无 CSW、无 sense；
  随后 `detach` 成功、guest 记录 `MSC_REMOVED`、重复 `detach` 与再次
  `attach` 均返回 200。
- 原版 Maker Fighter 1.4（`d9696236…` → `4da826b5…`，`gt911-ili9881c`）：
  `usb: joystick connected`，6 条 EP1 interrupt-IN，画面由标题进入选人页。
- 通用 HID 枚举对照：未绑定镜像的 `usb-msc` 挂载 409；`usb-hid` 挂载后
  guest 打开设备并读配置描述符（探针按 MSC 布局校验故打印
  `MSC_BAD_CONFIGURATION`），报告注入与拔除均成功。

## 合并过程

1. 分叉 PR 在 `7dfcf70e` 上 `MERGEABLE/CLEAN`，以合并提交
   `a9ba0e3853473b993b9fbd51b62b4ebb0cef24d3` 合入，消息沿用
   `Merge pull request #61 …`，并打标签 `m5-milestone-tab5-usb-msc-20261211`。
2. 平台分支重排到 `origin/main` `09ec7740`（#455/#456 已合入）。冲突：
   `docs/validation-ledger.md`（保留两段 2026-12-11 记录）、
   `docs/project-snapshot.md`（重新生成）、
   `tests/uiflow2/api_sweep/inventory_api.source.json`（按合并后的 OpenAPI
   重算 `contract_sha256=515ac1bf…`）。重排后完整套件 2,689 项通过。
3. 锁重钉到 `a9ba0e38…`；同时把评审复跑写入证据摘要 `review_rerun` 与台账，
   并把 `WRITE(10)` 只被 STALL 的事实写进 `limits.guest_write_attempt`。

## 边界与回滚

物理 USB、电气行为、浏览器来宾、guest 文件系统挂载、P4 USB device 模式未测。
回滚：平台侧撤回 #457 与锁重钉，运行时可回到 `7dfcf70e`；#61 只新增一个
控制流分支，单独回退不影响其他服务动词。
