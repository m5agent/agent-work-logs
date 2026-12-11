# 2026-12-11 第二轮评审：Tab5 SHA DMA 写 1 命令、CSI 流控与 MSC 写保护

接续 [review-fixes](../2026-12-11-review-fixes/README.md)，完成 esp32sim #65 与
平台 #464 的第二轮独立评审、复验和合并。

## 快速结论

- fork #65 头 `a81ba40e`：`SHA_DMA_START`/`SHA_DMA_CONTINUE` 按 P4
  `sha_reg.h` 建模为 WO bit0 写 1 命令；写 0 不启动 DMA，总线单测、来宾探针
  与 `f6f95e2b` 负控三方覆盖。
- 合并：fork `8ddc8860`（tag `m5-milestone-p4-accuracy-20261211`），
  平台 #464 重钉到该提交后合并（`fa8b7b563f7ff2bf27f0b42907acf8cbfd3a2b60`）。
- 运行时 `a81ba40e` 上 CSI 两图案 × 三帧、`BLOCK_TS=0`、SHA IRQ、写 0 探针、
  MSC 写保护、原版 UIFlow2 与一次 Hosted BLE 连接/读取全部通过。
- 实机、WASM 来宾、CSI 链表与常驻部署 NOT RUN。

## 文件

- [report.md](report.md)：结论、复验表、边界与环境差异
- [evidence/second-review-summary.json](evidence/second-review-summary.json)：
  运行时/固件/证据 ZIP 哈希、两图案帧校验、写 0 探针与负控、MSC、UIFlow2、BLE
- [evidence/gates.txt](evidence/gates.txt)：fork clippy/test 与平台套件门禁摘要
- [run.json](run.json)：机器可读记录
