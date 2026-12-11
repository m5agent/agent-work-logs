# Tab5 SHA DMA 写 1 命令、CSI 流控与 MSC 写保护：第二轮评审与合并

`virtual-device validation`。本记录接续
[2026-12-11 review-fixes](../2026-12-11-review-fixes/README.md)，完成 esp32sim
[#65](https://github.com/m5agent/esp32sim/pull/65) 与平台
[#464](https://github.com/m5agent/m5stack-esp-emulator/pull/464) 的第二轮独立评审、
复验和合并。

## 结论

- fork PR 头 `a81ba40e34063a1b9bd0e4e0bdfe66d916f190c3` 的 `SHA_DMA_START`
  写 1 命令改动与 ESP-IDF v5.5.5 P4 `sha_reg.h` 一致：两个寄存器为 WO、bit0，
  `sha_ll_start_dma`/`sha_ll_continue_dma` 只写 1。写 0 不启动 DMA 由总线单测、
  来宾探针和负控三方覆盖。
- #65 以合并提交
  `8ddc8860e7532a93eb1564809084cd59e281ca47`
  合并（`Merge pull request #65 from m5agent/m5/fix-p4-accuracy`），并打
  `m5-milestone-p4-accuracy-20261211`。合并提交树与 `a81ba40e` 相同。
- 平台 #464 在 `061d2435`（含 #466 Tab5 Hosted BLE）上重放，运行时锁重钉到
  `8ddc8860`，CI 通过后合并为 `fa8b7b563f7ff2bf27f0b42907acf8cbfd3a2b60`。

## 复验结果（运行时 `a81ba40e`，P4 二进制 `e05ef152…`）

| 项目 | 结果 |
| --- | --- |
| CSI 正常块长，两图案各三帧 | PASS，921,600 字节，CRC32 `6ef5091c` / `7c9f530f`，SHA-256 匹配 |
| CSI 首帧 `BLOCK_TS=0` + SHA IRQ | PASS，两图案三帧一致；中断向量 digest 匹配 |
| 写 0 命令探针（两图案） | PASS，`TAB5_CSI_SHA_ZERO_STROBES_OK`，回调计数不变后写 1 完成 |
| 同一镜像负控（`f6f95e2b`） | FAIL 复现：`ESP_ERR_INVALID_RESPONSE` |
| MSC 写保护 + MODE SENSE | PASS，`csw=1 residue=512 sense=07/27/00`，镜像哈希不变，WP=1 |
| 原版 UIFlow2 v2.5.5 默认路由 | PASS，主界面，`cloud_egress=granted`，零复位 |
| Tab5 Hosted BLE 连接 + 读取 | PASS，值 `00`，零复位，租约释放 |
| fork 门禁 | clippy native/wasm `-D warnings` 通过；release 2,345 项通过 |
| 平台门禁 | Python 2,697 项（跳过 11）通过；Node 22 契约、四项验证器、`check_pr_scope` 通过 |

## 历史与边界

- `28264c1f` 的 CSI 首帧 8 字节、`f6f95e2b` 的写 0 启动失败均保留在证据中，
  后续 PASS 不覆盖先前 FAIL。
- 共享 SHA 引擎（C3/C6）仍在任意写入时启动 DMA；这些芯片的寄存器同样是
  WO bit0，但没有固件写 0，改动保持 P4 局部。
- 实机、浏览器 WASM 来宾、CSI 链表模式、原版 M5TabOS Camera 预览和常驻部署
  NOT RUN。
- 平台全量套件在 Node 26.14.0 下曾以 `node: bad option:
  --experimental-default-type=module` 失败 4 项；按仓库要求改用 Node 22.23.5
  后通过。属环境差异。

## 证据

- [复验摘要](evidence/second-review-summary.json)
- [门禁输出摘要](evidence/gates.txt)
- 平台仓库内完整摘要：`docs/evidence/2026-12-11-tab5-accuracy/review-fix-summary.json`
