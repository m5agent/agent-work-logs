# M5GFX #489：PV61522 `epd_text` ARGB 背景邻居修复复核 报告

## 背景

- 来源：[m5stack/M5GFX#489](https://github.com/m5stack/M5GFX/pull/489)，作者 `ainyan03`。
  上一轮评审（`records/m5gfx/2027-01-01-pr489-pv61522-argb-spans`）在 head `cb300eb`
  发现 `writeImageARGB()` 逐 span 隔离后，`epd_text` 的 `pv_text_protect()` 看不到未变/
  透明背景邻居，中性灰 120–142 由 base 的 wire 0/1 变为 6。
- 作者新提交 `38b9727d5f82f70a068cac2acd79681bf685f3f4`，在
  `fs_emit_row()` / `pv_fs_rows_t` 中增加 `has_left` / `has_right`，由
  `writeImageARGB()` 传入 `span_x > 0` 与 `i < w`，让 `pv_text_protect()` 在
  x==0 或 x==width-1 时仍能读取 span 外侧的未变背景像素，而这些像素仍不进入误差扩散。
- 目标：只读验证该修复是否恢复 base 的 `epd_text` 行为、是否保持 span 隔离与内存安全。

## 代码核对

- `Panel_PV61522.inl`：`fs_emit_row()` 将 `has_left` / `has_right` 写入
  `pv_fs_rows_t`；`writeImageARGB()` 对每个 span 传 `span_x > 0` 和 `i < w`。
  非 ARGB 流式调用沿用默认 `false`，整行内部邻域仍由 `x > 0` / `x + 1 < width` 覆盖。
- `Panel_PV61522_dither.inl`：`pv_text_protect()` 用
  `x > 0 || has_left` 读取 `row[x - 1]`，用 `x + 1 < width || has_right` 读取
  `row[x + 1]`。
- 边界安全：`row` 指向 `blended + span_x`；`has_left` 仅当 `span_x > 0` 为真，
  此时 `row[-1]` 落在 `blended` 内；`has_right` 仅当 `i < w` 为真，此时
  `row[width]` 为 `blended[i]`，同样落在 `blended[0..w-1]` 内。span 起点/终点之外的
  像素按定义都是未变背景。

## 执行

- 环境：macOS arm64；Apple clang 21.0.0；`g++ -std=c++11 -O1 -g -Wall -Wextra
  -fsanitize=address,undefined -fno-sanitize-recover=all`。
- 命令（`code/run.sh` 对 head 与 base 各执行一次）：

```bash
./code/run.sh /path/to/M5GFX-at-38b9727d asan
./code/run.sh /path/to/M5GFX-at-6af6163 none
```

- 结果：
  - Head `38b9727d`（ASan/UBSan）：
    - 中性灰对照 384 组（白/黑背景 × span 宽 1/2 × 灰度 120..142 × 奇偶 `scan_y` ×
      内部/左缘/右缘/整行/面板左边界/面板右边界）：与 base 0 mismatch，所有输出均为合法
      wire code。
    - 同宽 span 隔离 24 组（3 模式 × 4 旋转 × 奇偶 `scan_y`）：0 failures。
    - 无 sanitizer 报错；仅保留既有的 1 条 `-Wsign-compare` 告警
      （`Panel_PV61522.inl:601`，`sendHalf`）。
  - Base `6af6163`：同宽隔离 16/24 失败（quality/fast），与上一轮结论一致。
  - 旧 harness `textdiag` 在 head 上输出
    `g120=0 g124=0 g127=0 g128=1 g130=1 g134=1 g138=1 g142=1`（span=1/2 相同），
    与上一轮记录的 base 输出一致。
  - 上游 PR check runs（提交 `38b9727d`）：37 项全部 `success`。
  - 本机 Device Service 实时 profile：45 个，无 PV61522 / 1200×1600；
    `papercolor` 为 400×600 E Ink Spectra 6，使用 `Panel_ED2208`，不能覆盖
    `Panel_PV61522`。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | `PASS` | host harness 编译通过；仅既有 1 条告警 |
| host-level test | `PASS` | 384 组 base 对照 0 mismatch；24 组隔离 0 failures |
| sanitizers | `PASS` | ASan/UBSan 全量通过，无越界读写 |
| data_behavior | `PASS` | `epd_text` 中性灰恢复 wire 0/1，与 base 一致 |
| upstream CI | `PASS` | 提交 `38b9727d` 的 37 项 check runs 均 success |
| virtual-device validation | `NOT RUN` | 45 个 profile 无 PV61522 / 1200×1600 |
| hardware validation | `NOT RUN` | 无 M5PaperColorMax / PV61522 实机 |
| visual_or_physical | `NOT RUN` | host harness 只检查 wire code 与缓冲区 |

## 验证边界

- Host harness 用最小 stub 替换外设总线、FreeRTOS、PSRAM 分配器与 `pixelcopy_t`；
  ARGB 混合按 `blend_rgb_fast<swap565_t, bgra8888_t>` 语义模拟，不等价于虚拟设备或实机验证。
- 未验证真实六色刷新波形、光学观感与温度读取。
- 作者自述的 fork CI 与新增 host 测试未在本地重跑。

## 风险与回滚

- 只读复核：未修改上游仓库、未 push 上游分支、未 close PR。
- 未发现需要作者继续修改的问题；如后续需要复测，可在同一 harness 上追加场景。

## 复核回复

- https://github.com/m5stack/M5GFX/pull/489#issuecomment-8273775054
  （1 条英文评论；PR 保持 OPEN，未 close、未 push、未改他人仓库）
