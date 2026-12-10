# 独立评审：Tab5 Device Service 只读 USB 磁盘镜像插拔

- 日期 `2026-12-11`
- 结果 `PASS`（评审并合并），附两条不阻塞的运行时边界
- 工作类型 `review` + `delivery`
- 分叉 PR [m5agent/esp32sim#61](https://github.com/m5agent/esp32sim/pull/61)，head `ac8566ec`，base `m5/main` `7dfcf70e`
- 平台 PR [m5agent/m5stack-esp-emulator#457](https://github.com/m5agent/m5stack-esp-emulator/pull/457)，head `24a0052c`（评审重排到 `09ec7740` 后）
- 评审者未参与实现；合并前在评审者自己的隔离实例上重跑

分叉合并提交 `a9ba0e3853473b993b9fbd51b62b4ebb0cef24d3`，标签
`m5-milestone-tab5-usb-msc-20261211`；平台锁重钉到该提交后，平台 PR 以合并提交
`6d529fbc` 合入 `09ec7740`。

## 结论

会话创建参数 `usb_msc_image_artifact_id` 把一段只读原始磁盘镜像绑定到原生
Tab5 会话，`/input` 的 `usb-msc` 通过既有 DWC2 主机通道挂载/拔除该 U 盘。
镜像经 artifact 只读读取，1..64 MiB、512 字节整扇区；未绑定镜像的挂载在
平台侧返回 `409 unsupported_input`，非 Tab5 或未声明 `tab5-usb-msc` 的运行时
在创建时返回 `409 not_supported_on_runtime`。数据面全部走模拟 DWC2 主机
通道和 guest DMA 缓冲，没有宿主侧伪造数据。

评审重跑确认：guest 读回 LBA 4 的 512 字节与上传镜像逐字节相等；拔盘后
guest 记录 `MSC_REMOVED`；原版 Maker Fighter 1.4 在同一运行时上用 `usb-hid`
收到 6 条 EP1 interrupt-IN 并走完菜单；未绑定镜像的 `usb-msc` 挂载被拒。

## 不阻塞的边界

1. **写命令只有 USB STALL，没有 SCSI 写保护 sense。**
   `esp-periph/src/usb_otg/host_msc.rs:59-62` 对 `WRITE(6)/WRITE(10)` 先置
   `(5,0x20)`，再由 `!input && want != 0` 覆盖为 `(7,0x27)` 并 `Err(STALL)`，
   于是合法 CBW 被整包 stall，guest 拿不到失败的 CSW 和 `REQUEST SENSE`。
   BOT 1.0 §5.3.2 要求合法 CBW 返回 CSW 状态失败、再由 `REQUEST SENSE` 报告
   DATA PROTECT。实测 guest 收到 `USB transfer status 4` 后仍可正常拔盘、
   再次挂载，会话不受影响；`MODE SENSE(6)` 也仍报写保护位，正常驱动不会写。
   该行为来自既有 MSC 模型，不是本 PR 引入，仓库也没有声称能返回该 sense；
   本轮把实测结果记录到证据摘要的 `limits.guest_write_attempt`，建议后续单独
   修：接受数据输出并回失败的 CSW。
2. **端口已被占用时再次挂载会静默替换设备。**
   `esp-periph/src/usb_otg.rs:301-305` 与 `host.rs:44-50` 直接替换
   `host.device`，不先产生拔除事件；重复 detach 返回成功（幂等）。这与既有
   `usb-hid` 语义一致，文档也只说“切换前先拔除”。实测在写命令 stall 之后
   `detach`、再次 `attach`、重复 `detach` 均返回 200。建议后续或改为拒绝，
   或在文档中写明替换语义。

其他核查：artifact 是服务级共享（与摄像头/麦克风夹具一致，本服务没有按客户端
划分 artifact 所有权），会话把镜像 ID 放进 `source_artifacts`，在会话存续期间
不被 GC 回收；宿主路径只出现在运行时命令行与日志，不出现在任何 guest 可见字段。

## 复跑证据

隔离 Device Service（`127.0.0.1:19110`），运行时按平台锁与
`scripts/esp32sim-service-control.patch` 在评审者机器上重建
（`runtime_binary_sha256=51356fed…`，debug 路径不同故与实现者 `6afddb9f…`
不同），加 `--debug usb_otg` 采集 DWC2 记录。

| 项 | 结果 |
| --- | --- |
| MSC 探针（镜像 `5bd764d0`） | `PASS`：`MSC_ENUMERATED`、`MSC_READ_SECTOR_4_OK`、`MSC_REMOVED`；LBA 4 逐字节相等；`ep=2 out 31/31`、`ep=1 in 512/512`、`ep=1 in 13/512` |
| 写命令探针 | `WRITE(10)` 得到 USB STALL（status 4），无 CSW、无 sense；随后拔盘/再挂载仍成功 |
| 原版 Maker Fighter 1.4 | `PASS`：`usb: joystick connected`，6 条 EP1 in 3/3，画面从标题进入选人 |
| 未绑定镜像的 `usb-msc` 挂载 | `409 unsupported_input` |
| 清理 | `purge=0` 后 `stopped`、`flash_retained=false`、`lease_active=false` |

固件与镜像哈希、证据 ZIP 哈希见 [证据摘要](evidence/msc-review-summary.json)、
[写命令](evidence/write-attempt-summary.json)、
[Maker Fighter](evidence/maker-fighter-review-summary.json)、
[通用 HID 枚举](evidence/hid-enumerator-summary.json)。

## 检查

- 分叉门禁（Rust 1.100.1）：`cargo test --release --workspace -- --include-ignored
  --skip external_` 2,331 项通过；`ESP32SIM_VQ_NATIVE=1` 原生 VQ 48 项通过；
  native 与 wasm clippy 在 `-D warnings` 下通过。
- 平台（Python 3.12.14、Node 22.23.5）：完整 unittest 2,689 项通过、11 跳过；
  Node contracts、OpenAPI 审计、runtime coverage、peripheral catalog、QEMU
  profiles、project snapshot、`git diff --check`、`check_pr_scope.py` 通过；
  `gh pr checks 457` 通过。
  （Node 26 会因 `--experimental-default-type=module` 失败 4 项，属环境问题。）
- 重排（rebase）到 `origin/main` `09ec7740` 时解决 `docs/validation-ledger.md`、
  `docs/project-snapshot.md`、`tests/uiflow2/api_sweep/inventory_api.source.json`
  冲突，重新生成快照并重算 `contract_sha256`。

## 未覆盖

物理 USB、电气行为、浏览器来宾、guest 文件系统挂载、P4 USB device 模式均为
`NOT RUN`。上述两条边界只在本机模拟环境中实测。

## 文件

- [报告](report.md)
- [结构化记录](run.json)
- [探针源码](code/msc_write.ino)
- [写命令与 HID 运行脚本](code/run_write_probe.py)
