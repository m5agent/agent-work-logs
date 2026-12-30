# M5GFX #481：PV61522 单行流垂直误差与宽度检查复核 报告

## 背景

- 来源：[m5stack/M5GFX#481](https://github.com/m5stack/M5GFX/pull/481)，
  新评论 <https://github.com/m5stack/M5GFX/pull/481#issuecomment-8207627520>
  （`ainyan03`，2026-12-30T02:39:46Z，英文）。
- 评论在 `e91cd1a` 上提出：单行流丢弃垂直误差并重复固定 `scan_y = 0` 图案（中等，询问在
  #481 还是 follow-up 修复）；`Panel_PV61522.hpp` 注释未列两种运行时最近色回退；
  `writePixels()` 在声明宽度流继续时缺少 `fw == width` 对称检查。
- 目标：只读核对这三项在 head `e91cd1a` 是否成立，并给出是否阻塞合并的建议。

## 结论

- 状态：`PASS`（`host-level test` + `code-level verification`；硬件/虚拟设备 `NOT RUN`）。
- 中等项成立：
  - 48 px 纯灰条带的 1 行流计数与评论表格逐项一致；连续 8 行流第 7 行分布更均匀。
  - 自下而上 8 次单行 `writeImage()` 在 quality/fast/text 下均产生 8/8 行相同颜色计数，
    即固定 `scan_y = 0` 左到右图案重复。
  - 代码位置：`Panel_PV61522.inl:167-205`（`fs_finish`/`fs_process_row` 的
    `partial`/`has_next` 路径）。
- 次要项 1 成立：`Panel_PV61522.hpp:12-16` 未提及透明像素行回退
  （`Panel_PV61522.inl:282-294`）与 PSRAM 分配失败回退（`Panel_PV61522.inl:81-87`）。
- 次要项 2 成立：声明宽度 40 的流在 `fs_col()==0` 时接 `writePixels()` 宽 48，
  最后 16/16 px 回退最近色；对照宽 40 为 6/16，`writeImage()` 宽 48 重开流为 10/16。
  代码位置：`Panel_PV61522.inl:438-446`，对比 `writeImage()` 的
  `Panel_PV61522.inl:351-355`。
- 建议：中等项涉及常见调用路径（从下到上 BMP、仿射逐行变化、`writeImageARGB()`/`copyRect()`）；
  修复范围可控时建议在 #481 处理，至少应在 PR 说明/头文件明确单行流与垂直分块限制；
  否则可拆 follow-up。两项次要项可在 #481 一并处理。

## 证据

### 代码或配置

- 目标 head：`e91cd1a976bad2e4b753e6cda471d1d22c25e2ca`（PR 保持 OPEN）。
- 引用的面板/抖动源码逐字取自该 head，未修改上游仓库。

### 执行

- 环境：macOS arm64；Apple clang 21.0.0；`g++ -std=c++11 -O2`。
- 命令（可重建，见 `code/run.sh`）：

```bash
./code/run.sh /path/to/M5GFX/checkout-at-e91cd1a all
./code/run.sh /path/to/M5GFX/checkout-at-e91cd1a stream
./code/run.sh /path/to/M5GFX/checkout-at-e91cd1a width
```

- 结果：
  - 全量：505 checks / 0 failures（`evidence/host-all.txt`）。
  - 单行流：12 checks / 0 failures（`evidence/host-stream.txt`）。计数示例：
    - `epd_quality` gray=64：1 行 `K:32 G:16`，连续流第 7 行 `K:18 R:4 G:24 B:2`。
    - `epd_quality` gray=128：1 行 `W:7 G:41`，连续流第 7 行 `W:14 R:12 G:14 B:8`。
    - `epd_fast`/`epd_text` gray=128：1 行 `G:48`，连续流第 7 行
      `W:8 R:9 G:22 B:9`。
    - 自下而上 8 行调用：quality/fast/text 均 `identical_code_counts_rows=8/8`。
  - 宽度检查：3 checks / 0 failures（`evidence/host-width.txt`）。
  - 虚拟设备 profile 实时检查：45 个 profile，无 PV61522 / 1200×1600 / papercolor-max；
    `papercolor` 为 400×600 E Ink Spectra 6，走 `Panel_ED2208`。
  - PR CI：37/37 pass（`evidence/pr-checks.txt`）。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | `PASS` | host harness 编译通过；PR CI 37/37 pass |
| host-level test | `PASS` | 505 checks / 0 failures |
| data_behavior | `PASS` | 单行流计数与评论表格一致；自下而上重复固定图案；宽度不匹配回退最近色 |
| virtual-device validation | `NOT RUN` | 45 个 profile 无 PV61522 / 1200×1600 / papercolor-max |
| hardware validation | `NOT RUN` | 无 M5PaperColorMax / PV61522 实机；作者实机结果未复验 |

## 验证边界

- Host harness 用最小 stub 替换外设总线、FreeRTOS、PSRAM 分配器与 `pixelcopy_t`；
  它验证 wire code、状态机和流行为，不等价于虚拟设备或实机验证。
- 未验证真实六色图案的主观观感、刷新波形、温度读取与光学标定效果。
- 作者自述的 ESP-IDF v5.5.7 构建和实机测试未在本次复核中运行。

## 风险与回滚

- 只读复核：未修改上游仓库、未 close PR、未 push 上游分支。
- 建议改动如后续提交：属于抖动质量/契约修正，可回退至最近色路径而不改变公共 API。

## 已发布回复

- <https://github.com/m5stack/M5GFX/pull/481#issuecomment-8207729639>
