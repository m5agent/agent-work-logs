# Spurious Dictionary Reader v0.1.0（Tab5）：E_NO_FRAME 归因到 esp32sim 缺 U-mode

## 任务背景

M5Burner 固件 **Spurious Dictionary Reader v0.1.0** 的审查任务 `job-373dfc866ee2` 以
`E_NO_FRAME` 收口：静态检查通过，但 60 s 虚拟设备观察没有得到可证明应用就绪的非黑帧，转人工复核。
本次任务是判断失败是否归因于 esp-emulator / QEMU 模型，并且只在可归因、可复现时提交 issue。

- 设备：Tab5（ESP32-P4NRW32，16 MiB flash / 32 MiB PSRAM），runtime `esp32sim`，board `m5stack-tab5-auto`
- 固件 BIN：`spurious_v0.1.0_m5tab5_standalone.bin`，1491472 bytes，
  SHA-256 `5774986f5cd107459631c87a51abd1de3702e2b79c3954cbe8b87c379deb5364`
- 实际执行镜像：16 MiB flash，SHA-256 `b70c3977627827d899a7b20b93fd541c61e8b3eaef4a78445294af7ac1c26f8b`，app0 1491428 bytes
- runtime：commit `28f532aa4a137dc37cabb4912bb3ffac7f52d023`，binary
  `937baec2e08bcd138b1d9a091983613c44fa0cc7d577b1554d85409fc8c53c4a`
- 固件源码：<https://github.com/Sudrien/spurious-dictionary-reader> tag `v0.1.0`
  （commit `d77e5d368d4d98adf11649eb5c9eb0c9b53a748e`），feckless-libs pin
  `aac226075d1c0a80164ce512e6d11f50ff503be9`

## 现象

60.37 s 观察窗口（`observation.status=PASS` 只表示会话保持 `running`；应用就绪为
`simulator HTTP 408 ready_timeout`）：

```
I (741)  tab5_storage: microSD mounted at /sd
I (1134) tab5_lcd: ST7121 initialised (720x1280)
I (1341) ST7123: Touch panel create success, version: 1.0.2
I (1343) feckless_umode: app in its box at 0x48387000, 24576 KB, 325 calls; 68 KB used by the load
I (1343) feckless_umode: the app's link address 0 is at 0x48388840
I (1343) standalone: the reader in a box of 24576 KB
I (1343) feckless_umode: app_main on core 1
E (1343) standalone: the reader ended: reason 1, ecall from M-mode at 0x48388368
I (1343) main_task: Returned from app_main()
```

- 15–60 s 共 11 次采样，帧恒为 720x1280 全黑（921600/921600 像素 `#000000`，唯一颜色 1 种，
  2760 bytes，SHA-256 恒为 `740fc68976dfcbfa9cdb9e08de790a1395dfa9b97a587f9482c9137d975d9966`）。
- QOM：`board/panel/frames` 954 → 4508，`soc/interrupts` 34250 → 156392，`soc/cycle`
  5985414000 → 27310039200；面板仍在扫描出帧。
- 无 panic、无复位（仅 1 次 POWERON）、无 coredump；flash 前后 `changed_bytes=0`。
- 触摸注入 (640,360) `accepted=false / timed out`，控制器 2 次 report、0 次 acknowledged。

## 排查与替代解释

按“现象分类 → 假设 → 证据”的顺序排除：

| 假设 | 证据 | 结论 |
| --- | --- | --- |
| 镜像/分区解析失败 | bootloader、分区表、app0 全部有效；`Loaded app from partition` 成功 | 排除 |
| 显示模型缺失或取帧路径停摆 | app 之前 `ST7121 initialised (720x1280)`；`panel/frames` 持续增长 | 排除 |
| 存储/触摸模型缺失 | `microSD mounted at /sd`；`ST7123 at 0x55` 成功 | 排除 |
| 固件自身崩溃/复位循环 | `crash-diagnostics.status=no_evidence`、`panic_count=0`、无 coredump、无重启 | 排除 |
| 启动竞态 | 串口时序稳定，失败点固定在 box 装载后约 1 ms | 排除 |
| U-mode/特权级模型缺口 | 三条独立固件在同一处报 `ecall from M-mode`；runtime 源码无 U-mode | **成立** |

固件侧：`standalone.c:89-104` 把内嵌 reader ELF 装入 PSRAM 的 U-mode box（24 MB 上限、64 KB 栈），
`feckless_umode_app_run_on(app, 1)` 在 core 1 运行；结束时打印 reason/mcause/pc（`standalone.c:105-107`）。
feckless-libs `aac22607` 的 `umode_run.c:170` 只把 `mcause & 0xfff == 8` 当系统调用；其余 trap 收敛为
`FECKLESS_UMODE_END_FAULT`（`:210-213`），枚举值 1（`feckless_umode_run.h:107-108`）。cause 11 的名字
即 `ecall from M-mode`（`umode_run.c:48-49`），与串口 `reason 1` 一致。

模拟器侧（commit `28f532aa`，用 `git show` 重新核对）：

- `riscv-rv32/src/exec.rs:284`：`Ecall => { cpu.trap(exc::ECALL_M, 0, pc); … }`，所有 ecall 无条件按 M-mode 上报；
- `state.rs:62` 的 `exc` 只有 `ECALL_M = 11`，没有 `ECALL_U = 8`；`state.rs:1-2` 注释写明 “Only M-mode exists”；
- `state.rs:417` 的 `trap()` 把 `mstatus.MPP` 恒置为 M；`state.rs:429-436` 的 `mret()` 只恢复 MIE 与 `pc = mepc`，不降权；
- `state.rs:388` 把 `pmpcfg/pmpaddr` 写入 `csr_other`，固件的 “PMP granularity 4 bytes” 自检能通过，但 load/store 从不做 PMP 检查。

故障 pc `0x48388368` 位于 box 基址 `0x48387000` 之后 0x1368、低于应用 link base `0x48388840`，与
#423（`0x483886f8` vs `0x48388f80`）和 Jinxed Writer（`0x480046f8` vs `0x48004f90`）同形：ecall 落在
feckless 在 box 起始分配的调用桩/装载区，不在应用 ELF 代码里；`mtval=0` 与 ecall 一致。

该固件的发布说明为 “v0.1.0: Convert to feckless-libs umode”，说明本版本才切换到 U-mode 沙箱；
后续若能取到上一版 BIN，可作为“非 umode 路径可出图”的行为对照。

## 结论与处置

- 归因：**esp32sim 缺 U-mode/特权级模型**，不是固件崩溃、镜像解析、QEMU 断言、启动竞态或取帧缺陷。
- 查重：仓库内 `U-mode`、`ECALL_U`、`privilege`、`mret`、`E_NO_FRAME`、`feckless`、`Spurious`、
  `dictionary` 均只命中 #423（同因）。按约定在 #423 追加证据评论：
  <https://github.com/m5agent/m5stack-esp-emulator/issues/423#issuecomment-7430596293>
- 未修改模拟器代码、未 push、未关闭 issue、未新开单。

## 证据等级

- **virtual-device validation**：`job-373dfc866ee2` 在 runtime commit `28f532aa` / binary `937bae…`
  上的一次完整会话（serial、QOM 快照与 diff、11 帧、flash diff、crash-diagnostics、events）。
- **code-level verification**：runtime `exec.rs:284`、`state.rs:62/388/417/429-436`（commit `28f532aa`）；
  固件 `standalone.c:78-107`（tag `v0.1.0`）；feckless-libs `aac22607` 的
  `umode_run.c:48-49/170/210-213`、`feckless_umode_run.h:107-108`。

## 未覆盖项与风险

- **NOT RUN** 物理 Tab5 实机验证：显示、触摸、词典检索、microSD 词库均未验证；
- **NOT RUN** umode 之前版本的对照运行（可区分“固件回归”与“模拟器缺口”）；
- **NOT RUN** Tab5 的 QEMU 后端对照（无可用 profile）；
- **NOT RUN** PMP 实际隔离验证（当前 runtime 无 U-mode，无法构造对照）；
- **NOT RUN** 修复后回归（本次只做归因）。

## 复现

1. 用上述 BIN 组成 16 MiB Tab5 flash（bootloader @0x2000、partition table @0x8000、app0 @0x10000，
   app0 镜像 1491428 bytes），board `m5stack-tab5-auto`，SD 可空。
2. 运行 ≥ 5 emulated 秒，串口应出现上文序列，`--tft-png` 输出 720x1280 全黑。
3. CLI 与最小 U-mode 探针见 #423 正文/评论（本地资产路径以占位符表示）。
