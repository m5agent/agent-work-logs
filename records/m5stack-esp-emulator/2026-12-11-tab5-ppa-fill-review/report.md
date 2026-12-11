# Tab5 PPA 填充修复的独立评审与合并 报告

## 背景

- 来源：esp32sim #64（评审头 `ad47a529`，基线 `505246cf`）与平台 #461（评审头 `7f536b4c`，
  基线 `f8419d1c`）。
- 现象或需求：M5TabOS 0.9.2 在 P4 PPA 自检里收到 `0x0c18` 而不是 `0x0863`，串口报
  `preenchimento por PPA escreveu 0c18 em vez de 0863`，随后回退 CPU 清屏。
- 目标：确认模型确实按输出格式转换固定像素填充，与其他 pxa 路径、ESP-IDF 驱动和
  原版固件一致；独立重跑后合并两条 PR。

## 结论

- 状态：`PASS`（virtual-device validation + code review）。esp32sim #64 合并为
  `67156ebf`（标签 `m5-milestone-tab5-ppa-fill-20261211`），平台 #461 合并为 `70b8f574`，
  平台锁 `ref`/`commit` 均指向 `67156ebf`。
- 根因判断：旧模型把 `BLEND_FIX_PIXEL` 当已打包的像素，按输出字节数截取低位。
  正确行为是把寄存器当作 `0xAARRGGBB`，按 `BLEND_TX_CM` 打包一次后重复。
- 改动范围：`esp-periph/src/ppa.rs` 的填充分支与 ECO5 门控、`esp32p4` 的构造路径，
  以及三处单测期望值；平台只改运行时锁与权威文档/证据。

## 证据

### 代码或配置

```text
ppa.rs fill: fixed = reg(0x4c); match tx_cm {
  ARGB8888|RGB888|RGB565 => encode(tx_cm, [Argb::from_word(fixed)], gray).repeat(n),
  GRAY8  if extended_fill => vec![fixed as u8; n],
  YUV422_UYVY if extended_fill => fixed.to_le_bytes().repeat(n/2)   // 宽度偶数
  _ => Err(0x24) }
extended_fill = wafer_major >= 3   // IDF v5.5.5 ppa_ll.h: GRAY8/UYVY 自 P4 ECO5 起
```

### 执行

- 环境：macOS ARM64、Rust 1.100.1、Node 22.23.5、ESP-IDF v5.5.5、Python 3.13。
- 命令（全部经共享 `heavy.lock` 串行）：
  `cargo test --release --workspace`；`cargo clippy --workspace --all-targets -- -D warnings`；
  `cargo clippy --release --target wasm32-unknown-unknown -p esp32sim-wasm --features jit-tests -- -D warnings`；
  `PYTHONPATH=platform/tools python3 -m unittest discover -s platform/tests -p 'test_*.py'`；
  `npm run --prefix platform/tests test:contracts`；
  四个生成器 `--check`；`check_pr_scope.py`；`git diff --check`；
  隔离 Device Service（`platform/tools/serve.py`，自有端口与状态目录）按 19100–19299
  自选端口运行 M5TabOS 0.9.2 / UIFlow2 v2.5.5 / ECO5 探针。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | PASS | cargo workspace 2258 通过、两个 Clippy 闸门、平台 2694 项、Node 契约 |
| transport | PASS | Device Service `/serial`、`/frame.png`、`/input`、`/device-state` 会话内取数 |
| device_response | PASS | M5TabOS 自检标记、UIFlow2 启动菜单、探针 `PPA_PROBE_PASS` |
| data_behavior | PASS | RGB565 `6308`/`80fe`、ARGB/RGB 字节序、GRAY8 `a1`（两组系数）、UYVY `55ffaaff` |
| visual_or_physical | PARTIAL | 720×1280 帧哈希一致；物理面板未测 |

## 逐项评审发现

1. **转换正确性**（`esp-periph/src/ppa.rs:270-287`）。RGB565 逐通道截断
   （`r>>3`、`g>>2`、`b>>3`）与 ESP-IDF `components/esp_driver_ppa/test_apps/main/test_ppa.c`
   （`b774170f`，L593 起）一致；`0xFFFFD000 → 0xFE80` 反展开为 RGB(255,211,0)，与
   `examples/peripherals/ppa/ppa_transform/golden_result.ppm` 的边框一致，可区分截断与舍入
   （四舍五入会得到 `0xFE60`/RGB 207）。ARGB8888 保留 alpha、RGB888 丢弃 alpha，均按
   小端 `B,G,R,A` / `B,G,R` 落内存。GRAY8 取固定像素低字节，与 v6.1 `ppa_ll.h:131`
   “SRM 与 Blending（不含 Fill）”的系数说明一致；UYVY 直接按寄存器小端四字节写出，
   与 IDF 测试的 `y<<24|v<<16|y<<8|u` 打包一致（模型侧即 `U,Y0,V,Y1`）。
2. **驱动允许的填充格式全部覆盖**：IDF `ppa_types.h` 的 `PPA_FILL_COLOR_MODE_*` 只有
   ARGB8888/RGB888/RGB565/GRAY8/YUV422_UYVY；YUV420 在 LL 中被注释掉。模型对其余值
   返回 `Err(0x24)`，与驱动拒绝一致。
3. **测试独立性**。Rust 单测向量分别来自 IDF 驱动测试（`0x80FF55AA → B5 FA`、
   UYVY 打包）、`ppa_transform` golden（琥珀色）、M5TabOS 实测（`0x0863`）和
   GRAY8 的判别性向量 `0x000000A1`（若走系数转换会得到 `0x35`）。不是用模型自身算出的值。
4. **小边界（未阻断）**：`CM_YUV422_UYVY` 填充要求 *block* 宽度为偶数并返回 `Err(0x3c)`，
   而 IDF 只校验 `pic_w` 与 `offset_x` 偶数；奇数宽 block 的行为没有硬件依据，模型选择
   fail-closed。`Ppa::new()`（S31 路径）默认开启 `extended_fill`，属未单独验证的
   S31 能力扩大；这两点均未在本次运行中触发。
5. **文档**：缺口登记把 OPEN 移入“已关闭缺口”，条件（`0xFF080C18 → 0x0863`、GRAY8 系数、
   M5TabOS 新串口）都有对应证据；台账保留基线 FAIL。证据 JSON 新增 `review_replay`。

## 验证边界

- 物理 Tab5、原版 Tab5 浏览器 WASM、完整外设矩阵：`NOT RUN`。
- esp32sim `--include-ignored` 固件级黄金用例与 WASM 演示冒烟：`NOT RUN`，本机无
  `web/wasm/fw` 演示固件（需 `tools/fetch-demo-assets.sh`），本次以原版固件实跑覆盖 PPA。
- GRAY8 填充“不做系数转换”只能由 IDF 文档与驱动语义支持，尚无硅片逐字节对照。
- 合并公共 `main` 后未在含 SVC-04 的平台基线上再跑一次来宾；SVC-04 不触及 PPA 数据面。

## 回滚

平台把 `scripts/esp32sim-runtime.lock.json` 的 `ref`/`commit` 指回 `ad47a529`（或更早的
`505246cf`）并重建运行时即可回到旧行为；esp32sim 侧 `git revert <合并提交>`。
