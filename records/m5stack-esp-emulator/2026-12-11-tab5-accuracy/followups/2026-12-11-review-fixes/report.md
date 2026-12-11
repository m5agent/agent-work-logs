# 2026-12-11 Tab5 P4 精度评审修复

## 根因与修改

- CSI 的源流控 `TT_FC=4` 在 `28264c1f` 被错误地按 `BLOCK_TS` 收尾。
  新模型按帧尾的末次握手完成源流控，按 `BLOCK_TS + 1` 个源传输拍完成
  DMAC 流控 `TT_FC=2`。目标映射逐段检查后才写入。源流控的来宾代码负责
  为完整帧分配缓冲区，硬件只接收目的地址。
  [运行时](https://github.com/m5agent/esp32sim/blob/f6f95e2b2aa101d990413dfcdab2a0d4a7a84024/esp32p4/src/dw_dma.rs#L35) · [DesignWare §2.9–2.10](https://picture.iczhiku.com/resource/eetop/wyKEEOUFJDggQnvB.pdf#page=46)
- SHA 的 AXI-GDMA OUT 传输成功后，P4 中断源 70 报告 SHA 完成。P4 专用
  寄存器模型复用共享压缩引擎。寄存器
  `SHA_IRQ_ENA` 控制输出，`SHA_CLEAR_IRQ` 写 1 清除。短描述符链保留
  AXI-GDMA 描述符错误。轮询与 DMA_CONTINUE 兼容。
  [运行时](https://github.com/m5agent/esp32sim/blob/f6f95e2b2aa101d990413dfcdab2a0d4a7a84024/esp32p4/src/bus.rs#L675) · [ESP-IDF v5.5.5 中断源](https://github.com/espressif/esp-idf/blob/b774170ff46c393eeb5e495ea37936038d3f4f4f/components/soc/esp32p4/include/soc/interrupts.h)
- 平台 PR 在 `8c9f15335b6a8c2d8b9d04a16319e3aa029dca46` 上重放，保留 #463 和 #465 的目录与台账，运行时锁的
  `ref` 和 `commit` 均为 `f6f95e2b2aa101d990413dfcdab2a0d4a7a84024`。下一轮复审需要在 fork 合入后钉到实际合并提交。
  [fork #65](https://github.com/m5agent/esp32sim/pull/65) · [平台 #464](https://github.com/m5agent/m5stack-esp-emulator/pull/464)

## 虚拟设备取证

ESP32-P4 运行时二进制 SHA-256 为 `284c685fceb09996a1fe5c667d5b0c2a86dd022b006fd4db91baf12ca08f9fdb`。平台用本地 checkout 按锁安装
Service patch、校验 ROM 和 Tab5 C6 sidecar。上传完整 Flash 后使用单独会话，
证据 ZIP 校验后以 `purge=0` 停机，释放租约和可变 Flash。
[运行时、应用输入和清理摘要](evidence/review-fix-summary.json)

| 固件 | SHA-256 |
| --- | --- |
| CSI 原驱动块长 | `3720fe7d864464c157787ee3f0ea37147ab9e19aa5288db872afb42d1348093d` |
| CSI 首帧 BLOCK_TS=0 与 SHA IRQ | `4e5697c87959eec01ea74cb988bf77650a026c88f990ba902f9388ea6b59b4cb` |
| 独立评审原诊断 | `16410b43a0952abdbbfff3527b0452e38a31d3ec499c9431e713482a05010b58` |
| MSC 写保护 | `a51d621e520f8dce4e3a4d0342048fa03140b7c61fe8d6e71c688b24fd853d4a` |
| MSC MODE SENSE | `3d6a893c3d7b875df3ce3965906c5a35eece724a1ca134052f3e4c73654c515b` |
| 原版 UIFlow2 v2.5.5 | `979fb10cf27af7f3211e416531c255ffeaaa3415f22c35f41fa06811149733a8` |

正常块长和首帧 `BLOCK_TS=0` 的两种固件均按两个图案各采集三帧。
每帧 921,600 字节，所有缓冲区与宿主 CRC32/SHA-256 一致，控制器均记录完成，
未出现 FIFO stall。

| 图案 | CRC32 | 帧 SHA-256 |
| --- | --- | --- |
| 0 | `6ef5091c` | `668b0a4136236031ec958bd98f9066294fb09fb9fe0e3d2ef06a0de5f6aa7ca5` |
| 1 | `7c9f530f` | `38d19b3b39c3e0885b14257b396a653e060146f340499c069499d65f4a877477` |

独立评审原固件在旧运行时只写入首帧 8 字节、CRC32 `5f32653d` 并出现 FIFO
stall。新运行时同一固件得到完整首帧，CRC32 `6ef5091c`。十个向量共发生
11 次 SHA 完成回调，其中 4097 字节向量由 IDF 拆成两次 DMA，
独立评审旧候选为 0 次。新增 ISR 等待夹具的 55、56、64、119、120 字节向量分别
累计 1、2、3、4、5 次回调，所有摘要匹配。120 字节向量跨两个描述符。
[原失败记录](../2026-12-11-independent-review/report.md) · [新夹具构建与运行](https://github.com/m5agent/m5stack-esp-emulator/blob/e628e73fd3ec4bebe41b2bba757b3ef792a5f359/tests/firmware/tab5_csi/README.md)

MSC 保留只读介质的写保护语义，`WRITE(10)` 数据阶段完成后回报失败 CSW、`residue=512` 和
`07/27/00`，LBA 4 读回一致。MODE SENSE(6) 返回 `03008000`。
拔盘后介质 SHA-256 `5bd764d0b98ca3dc138871bcb2c6b55833eaed74515b636a2c578cc1e9c401c3` 与上传一致。
UIFlow2 默认会话 `cloud_egress=granted`，零复位，主界面显示 Offline / Connecting，面板扫描
6→425，取得 8 个不同画面摘要。

## 本地门禁

- `cargo test --release --workspace -- --include-ignored --skip external_` 通过 2342 项。
  Rust stable 1.100.1，使用 fork CI 固定 ROM 和镜像。原生 `--workspace --all-targets`
  和 WASM `--target wasm32-unknown-unknown -p esp32sim-wasm --features jit-tests` 的
  Clippy 均以 `-D warnings` 通过。证据脱敏扫描及差异空白检查通过。
- `PYTHONPATH=platform/tools python -m unittest discover -s platform/tests -p 'test_*.py'`
  执行 2695 项，跳过 11 项，失败 0 项。四个生成契约验证器、
  Node 22.23.5 的 38 项契约和 `check_pr_scope.py --base origin/main --head HEAD` 通过。
- S3、C3、C6、P4 的 hello 固件分别执行七次交错配对，串口 SHA-256 和指令数每次
  相同。CPU user 时间是本机虚拟设备测量。
  [原始样本和固定资产摘要](evidence/hello-summary.json)

| 夹具 | 指令数 | 基线 CPU user 中位数（秒） | 修复 CPU user 中位数（秒） |
| --- | ---: | ---: | ---: |
| hello | 4,294,726 | 0.0585 | 0.0582 |
| c3-hello | 480,000,000 | 0.3531 | 0.3549 |
| c6-hello | 480,000,000 | 0.2035 | 0.2052 |
| p4-hello | 1,080,000,000 | 1.9704 | 1.9596 |

首轮把 IRQ 字段加到共享 SHA，C3 中位数为 0.3569→0.4124 秒。
最终实现把 IRQ 寄存器放到 P4，C3 中位数为 0.3531→0.3549 秒。
[首轮对照](evidence/hello-initial-summary.json)

首轮 IDF 探针构建因头文件寄存器别名失败，改用 SDK LL 后重建。
Node 22 首轮因新 worktree 尚未安装锁定的 Playwright 依赖退出，执行 `npm ci`
后通过。评审原镜像的首轮校验脚本曾把十个 SHA 向量当成十次 DMA，漏计 4097 字节
向量的第二次 DMA。随后按 ESP-IDF v5.5.5 的 3968 字节上限计算预期回调数。
平台全量首轮缺少 CI 固定的 `littlefs-python==0.19.0`，且部分 Python 测试
调用了使用不同参数集的系统 Node。保留首轮 6 个失败、7 个错误及 58 项跳过，
按 CI 依赖与 Node 22 重跑全量。

## 边界与回退

实机、WASM 来宾、CSI 链表、原版 M5TabOS Camera 预览和常驻部署均为 `NOT RUN`。
UIFlow2 只验收默认启动、可见画面和出站许可状态。云应用配对、硅片缓存行为与 IRQ
时延未覆盖。恢复旧实现需成对回退平台锁和 fork 提交，历史失败仍见原评审。
