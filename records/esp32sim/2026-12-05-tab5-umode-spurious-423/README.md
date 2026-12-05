# Tab5 U-mode 归因：Spurious Dictionary Reader v0.1.0（#423 追加证据）

- 日期：`2026-12-05`
- 结果：`PASS`（归因完成；固件功能未验证）
- 工作类型：`issue`
- 问题来源：<https://github.com/m5agent/m5stack-esp-emulator/issues/423#issuecomment-7430596293>
- 源码版本：runtime `m5agent/esp32sim@28f532aa4a137dc37cabb4912bb3ffac7f52d023`；固件 `Sudrien/spurious-dictionary-reader@v0.1.0`
- 环境：esp32sim 虚拟 Tab5（`m5stack-tab5-auto`，16 MiB flash / 32 MiB PSRAM），Apple arm64

## 结论

Spurious Dictionary Reader v0.1.0 的 60 s 全黑帧（`E_NO_FRAME`）与 #423 同因：esp32sim 的 RISC-V 核不实现
U-mode，`mret` 不按 `mstatus.MPP` 降权，U-mode 应用的首个 `ecall` 被恒报为 `mcause=11`
（`ecall from M-mode`），feckless 宿主按 fault 结束应用，画面从未绘制。

这是该根因的第三个独立固件。本固件新增的证据是：面板、触摸、USB host、microSD 都在 box 装载前
初始化成功（`ST7121 initialised (720x1280)`、`microSD mounted at /sd`），因此黑帧不是显示或取帧
路径缺陷。按查重约定，只在 #423 追加证据评论，未新开 issue、未改代码、未 push 上游。

## 关键证据

- 串口在 t≈1.34 s 打印 `the reader in a box of 24576 KB` 后紧接
  `E standalone: the reader ended: reason 1, ecall from M-mode at 0x48388368`，随后
  `main_task: Returned from app_main()`，再无应用日志。
- 60.37 s 内 11 次采样，720x1280 帧 921600/921600 像素为 `#000000`，SHA-256 恒为
  `740fc68976dfcbfa9cdb9e08de790a1395dfa9b97a587f9482c9137d975d9966`；
  `board/panel/frames` 954 → 4508，面板仍在扫描。
- 无 panic、无复位、无 coredump；flash 前后 `changed_bytes=0`；触摸注入 `accepted=false / timed out`。
- runtime 侧：`riscv-rv32/src/exec.rs:284` 无条件 `ECALL_M`；`state.rs:62` 无 `ECALL_U`；
  `state.rs:417` 的 `trap()` 固定 `MPP=M`；`state.rs:429-436` 的 `mret()` 不降权。
- 固件侧：`m5tab5/main/standalone.c:89-107`；feckless-libs `aac22607` 的
  `umode_run.c:170`（只认 mcause=8）与 `:210-213`（其余为 `END_FAULT=1`）。

## 文件

- [report.md](report.md)：完整归因报告
- [run.json](run.json)：机器可读记录
- `evidence/`：串口、QOM/flash diff、观察摘要、runtime 源码摘录、已发布评论正文
- `patches/`、`code/`：不适用（只做归因，无代码改动）

## 未覆盖项

- 物理 Tab5 实机验证（显示、触摸、词典检索、microSD 词库）；
- umode 之前版本的对照运行；
- Tab5 的 QEMU 后端对照（无可用 profile）；
- PMP 实际隔离验证；
- 修复后回归（本次不改代码）。
