## 同根因的第三个固件（Spurious Dictionary Reader v0.1.0，Tab5）

本 issue 的 U-mode / `mret` 不降权在第三个独立固件上复现，串口 trap 文本与 mcause 与前两个固件一致。这个固件带来两个新增证据：**面板、触摸、SD 在 box 之前就已初始化成功**（黑帧不是显示链路缺陷）；该版本的发布说明正是 “Convert to feckless-libs umode”。

### 固件与任务

- 固件：**Spurious Dictionary Reader v0.1.0**（M5Burner 版本 ID `2129043764968992771`），BIN `spurious_v0.1.0_m5tab5_standalone.bin`（1491472 bytes，SHA-256 `5774986f5cd107459631c87a51abd1de3702e2b79c3954cbe8b87c379deb5364`）
- 设备：Tab5（ESP32-P4NRW32，16 MiB flash / 32 MiB PSRAM），runtime `esp32sim`，board `m5stack-tab5-auto`
- 审查任务 `job-373dfc866ee2`，lane `SIM_PARTIAL`，status `manual_review`，error `E_NO_FRAME`
- 实际执行 Flash 镜像（16 MiB）SHA-256 `b70c3977627827d899a7b20b93fd541c61e8b3eaef4a78445294af7ac1c26f8b`，app0 1491428 bytes
- runtime commit `28f532aa4a137dc37cabb4912bb3ffac7f52d023`，binary SHA-256 `937baec2e08bcd138b1d9a091983613c44fa0cc7d577b1554d85409fc8c53c4a`，ROM SHA-256 `948f2c7d108d04a9c3a982f9c1c498fb17f2c4a68abc51f87782592034d7ce44`
- 固件源码 tag `v0.1.0`（commit `d77e5d368d4d98adf11649eb5c9eb0c9b53a748e`），feckless-libs pin `aac226075d1c0a80164ce512e6d11f50ff503be9`（与 Jinxed Writer 同一 pin）

### 现象

60.37 s 观察窗口（`observation.status=PASS` 只表示会话保持 `running`；`wait.json` 的应用就绪实为 408 `ready_timeout`）：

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

- 该固件先在 core 0 上做 `lcd_init()`/`gfx_init()`（`standalone.c:78-84`），再装 box、在 core 1 跑 reader（`standalone.c:104`）。`ST7121 initialised (720x1280)` 说明显示链路可用：黑帧是“应用没跑起来”，不是显示模型缺失或取帧路径停摆。
- app 结束后 `main_task: Returned from app_main()`，此后串口无新输出（`serial_next_offset` 恒为 6467）。
- 15–60 s 共 11 次采样，720x1280 RGB 帧全黑：921600/921600 像素为 `#000000`，唯一颜色 1 种，2760 bytes，SHA-256 恒为 `740fc68976dfcbfa9cdb9e08de790a1395dfa9b97a587f9482c9137d975d9966`。
- 同期 QOM：`board/panel/frames` 954 → 4508，`soc/interrupts` 34250 → 156392，`soc/cycle` 5985414000 → 27310039200 —— 面板仍在扫描出帧。
- 无 panic、无复位（`reset_reports` 仅 1 次 POWERON）、无 coredump（`crash-diagnostics.status=no_evidence`，`panic_count=0`）；flash 前后 `changed_bytes=0`。
- 触摸注入 (640,360) `accepted=false / timed out`，控制器 2 次 report、0 次 acknowledged（应用未消费输入）。

### 归因：仍是 esp32sim 无 U-mode，`mret` 不降权，首个 ecall 得到 `mcause=11`

固件侧（tag `v0.1.0`）：

- `m5tab5/main/standalone.c:89-104` 把内嵌 reader ELF 装进 PSRAM 的 U-mode box（24 MB 上限、64 KB 栈），`feckless_umode_app_run_on(app, 1)` 在 core 1 运行；结束即打印 reason/mcause/pc（`:105-107`）并 `return`。
- feckless-libs `aac22607` 的 `components/feckless_umode/src/umode_run.c:170` 只把 `mcause & 0xfff == 8` 当系统调用；其它 trap 收敛为 `FECKLESS_UMODE_END_FAULT`（`:210-213`）。该枚举值即 **1**（`feckless_umode_run.h:107-108`：`END_EXIT=0`、`END_FAULT=1`）；cause 11 的名字正是 `ecall from M-mode`（`umode_run.c:48-49`）。串口的 `reason 1` 与该枚举一致。

模拟器侧（commit `28f532aa`，本次用 `git show` 重新核对，非沿用本 issue 结论）：

- `riscv-rv32/src/exec.rs:284`：`Ecall => { cpu.trap(exc::ECALL_M, 0, pc); … }` —— 所有 ecall 无条件按 M-mode 上报。
- `riscv-rv32/src/state.rs:62` 的 `exc` 只有 `ECALL_M = 11`，没有 `ECALL_U = 8`；`state.rs:1-2` 注释写明 “Only M-mode exists on the C3”。
- `state.rs:417` 的 `trap()` 把 `mstatus.MPP` 恒置为 M；`state.rs:429-436` 的 `mret()` 只恢复 MIE 和 `pc = mepc`，从不按 `mstatus.MPP` 降权。
- `state.rs:388` 把 `pmpcfg/pmpaddr` 写入 `csr_other`：本固件的 “PMP granularity 4 bytes” 自检因此能通过、box 也报 24576 KB，但 load/store 从不做 PMP 检查，隔离只是表面通过。

故障 pc `0x48388368` 在 box 基址 `0x48387000` 之后 0x1368，但低于应用 link base `0x48388840`，与 #423（`0x483886f8` vs `0x48388f80`）、Jinxed Writer（`0x480046f8` vs `0x48004f90`）同形：ecall 落在 feckless 在 box 起始分配的调用桩/装载区，不在应用 ELF 代码里；`mtval` 为 0，与 ecall 的 trap 参数一致。

### 为什么不是本固件的缺陷

- 三个固件（本 issue 的 Errant、Jinxed Writer、本固件）来自同一作者、三个不同 ELF、三个不同故障 pc，全部在 box 装入后约 1 ms 报 `ecall from M-mode`；本固件的 `feckless_umode_load` 成功（日志已打印 “the reader in a box of 24576 KB”），不是装载失败。
- 面板、触摸、USB host、microSD 都在应用之前初始化成功，排除显示、输入与存储模型缺失。
- 无 panic、无复位循环、无 coredump、flash 前后 0 变化，排除固件崩溃、镜像/分区解析与启动竞态。

### 复现

1. 用上述 BIN 组成 16 MiB Tab5 flash（bootloader @0x2000、partition table @0x8000、app0 @0x10000，app0 镜像 1491428 bytes），board `m5stack-tab5-auto`，SD 可空。
2. 运行 ≥ 5 emulated 秒；串口应在 t≈1.34 s 打印上面那段序列（box 24576 KB、pc `0x48388368`），之后不再有应用日志，`--tft-png` 输出为 720x1280 全黑。
3. CLI（占位符替换为本地资产路径）：

   ```bash
   esp32sim-p4 --board m5stack-tab5-auto \
     --rom $ROM_DIR/esp32p4_rev0_rom.elf --boot rom \
     --flash-image flash.bin --console both --max-seconds 5 \
     --sd sd.img --tft-png frame.png
   ```

4. 最小 U-mode 探针同本 issue：M-mode 下设置 `mstatus.MPP=U`、`mepc=<user code>` 后 `mret`，user code 执行 `ecall`；期望 `mcause[11:0]=8`，当前 runtime 得到 `11`。

### 期望

同本 issue：`mret` 按 `mstatus.MPP` 切换特权级；U-mode 的 `ecall` 产生 `mcause=8`，M-mode 的 ecall 仍为 11；PMP 真正参与访问检查。修复后本固件应越过 “the reader in a box of 24576 KB”，进入词典绘制路径（出现非黑帧或后续应用日志）。

### 证据等级

- **virtual-device validation**：`job-373dfc866ee2` 在 runtime commit `28f532aa` / binary `937bae…` 上的一次完整会话（serial、QOM 快照与 diff、11 帧、flash diff、crash-diagnostics、events）。
- **code-level verification**：runtime 源码 `exec.rs:284`、`state.rs:62/388/417/429-436`（commit `28f532aa`）；固件 `standalone.c:78-107`（tag `v0.1.0`）与 feckless-libs `aac22607` 的 `umode_run.c:48-49/170/210-213`、`feckless_umode_run.h:107-108`。
- 与本 issue 的关系：同一条 ecall 路径、同一 runtime commit、同一 mcause 误报。按查重约定追加证据，不另开单。

### NOT RUN

- 物理 Tab5 实机验证（显示、触摸、词典检索、microSD 词库均未验证）；
- 该固件 umode 之前版本的对照（发布说明为 “Convert to feckless-libs umode”；若能取到上一版 BIN 可作行为对照），本次未运行；
- QEMU 后端对照（Tab5 无可用 qemu profile）；
- PMP 实际隔离验证（当前 runtime 无 U-mode，无法构造对照）；
- 修复后回归（本评论只补证据，不改代码）。
