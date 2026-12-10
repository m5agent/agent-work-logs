# 独立评审：Tab5 Device Service USB MSC 只读镜像插拔

（草稿，数字待复跑后填入）

## 范围

- 分叉 PR https://github.com/m5agent/esp32sim/pull/61，head `ac8566ec`，base `m5/main` `7dfcf70e`
- 平台 PR https://github.com/m5agent/m5stack-esp-emulator/pull/457，head `7e5cf682`，运行时锁指向分叉 head
- 评审者未参与实现

## 静态评审结论

1. 运行时控制流转发（`esp-soc/src/machine/web.rs:555`）把 `usb-msc`/`usb-msc fs` 交给
   `BoardModel::board_command`，P4 侧 `esp32p4/src/soc.rs:320` 调用既有
   `Dwc2::attach_msc`。镜像由 `--usb-msc-image` 读入为 `Arc<[u8]>`（`esp-periph/src/usb_otg.rs:293`），
   `set_msc_image` 拒绝空镜像和非 512 整倍数。
2. USB 数据面走既有 DWC2 host 通道：`esp-periph/src/usb_otg/host.rs:130-179` 从 QTD 指向的
   guest DMA 缓冲读 CBW、写回 READ(10) 数据；`host_msc.rs` 仅做协议解析，没有宿主侧数据注入。
3. 只读性：镜像只读副本，无写路径；`MODE SENSE(6)` 报 WP 位（`host_msc.rs:47`）。写命令
   `WRITE(6)/WRITE(10)` 落到 `host_msc.rs:59-62` 的 `_` 分支：先置 `(5,0x20)`，再由
   `!input && want != 0` 置 `(7,0x27)` 并返回 `Err(STALL)`。
   -> 问题（非阻塞，见下）：BOT 规范要求在合法 CBW 下返回失败的 CSW 并让 REQUEST SENSE
   报告 DATA PROTECT，而不是 STALL 该管道；当前实现把 CBW 本身 STALL，guest 取不到
   `key=7/asc=0x27`。好驱动会先读 MODE SENSE 看到 WP，因此不会触发；但“写保护 sense”
   实际不可达，文档也没有声称它可达。
4. 平台侧：`usb_msc_image_artifact_id` 仅接受 SHA-256（`device_service.py:14589`），尺寸
   1..64 MiB 且 512 对齐（`:14801`），非 Tab5/native 或运行时缺少 `tab5-usb-msc` 时 409
   （`:14653`、`:14700`）；镜像 artifact 进入 `source_artifacts`（`:15406`）随会话保活，
   GC 只在会话结束后回收。
5. attach/detach 状态机：attach 走 `usb-msc` + `fs`，detach 复用既有 `usb-unplug`；
   guest 无设备时运行时返回 `ok:false`，平台转成 409 `runtime_input_rejected`；
   未绑定镜像的 `usb-msc` 输入在平台侧 409 `unsupported_input`（`:12263`）。
6. 宿主路径不出现在任何 guest 可见字段：会话快照只回传 artifact ID；`--usb-msc-image`
   的宿主路径只在运行时命令行与日志中，与既有 SD/摄像头/麦克风夹具一致。
7. 目录契约：`usb-host-p4-dwc` 从 `partial` 升为 `simulated`，带 data_plane、三条
   injection、`tested_devices: ["tab5"]`，新增外部用例 `tab5-usb-msc-device-service`
   与 `case_models` 映射，并把该模型从 Tab5 的 incomplete allowlist 移除；
   corep4x 仍为 `planned` 且保留 blocker，符合 README 的按后端/设备分别声明要求。
8. 文档：API 段、OpenAPI 创建字段/会话字段/输入 oneOf、审计清单（含 rejection-only
   用例与 contract_sha256）、台账/状态/backlog/gap register 一致；证据摘要中的
   固件、P4 二进制、镜像、扇区 4、证据 ZIP 哈希与原始 ZIP 逐项复核一致
   （镜像 `5bd764d0…`，LBA 4 逐字节相等，DWC2 `ep=2 out 31/31`、`ep=1 in 512/512`、
   `ep=1 in 13/512`），HID 证据 6 条 EP1 interrupt-IN 与三帧哈希也与声明一致。

## 复跑（待填）

## 结论（待填）
