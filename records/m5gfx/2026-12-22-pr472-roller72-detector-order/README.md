# M5GFX PR #472：M5Roller72 detector 顺序调整复核

- 日期：`2026-12-22`
- 结果：`PARTIAL`（host-level tests + code-level verification 通过；硬件与 virtual-device validation NOT RUN）
- 工作类型：`pr_review`
- 问题来源：https://github.com/m5stack/M5GFX/pull/472（作者 `ainyan03`，英文，OPEN，0 条评论）
- 源码版本：PR head `m5stack/M5GFX @ 79c9e8f905c200c5d9ec94289b57d5a529201ae6`，base `33fecf64ebaf1fbc3887e162f3626acbdb15e335`
- 环境：macOS arm64；Node v26.14.0；Apple clang；虚拟设备目录 45 个 profile，无 Roller72 profile（Dial 存在）

## 结论

改动与描述一致，未发现阻塞问题：

1. `detector_order.json` 新增 `roller72_detector` 先于 `dial_detector` 与 `dualkey_detector` 的约束，生成头文件与测试断言同步。
2. 根因成立：`board_M5Dial` 在 `gpio_power_hold_board_ids` 中，无 hint 时 `dial_detector` 优先级高于 `roller72_detector`；即使 NVS hint 为 Roller72，hold 家族仍先跑 Dial。Dial SPI probe 会驱动 G4/G5/G6/G7/G8，其中 G5/G6/G7/G8 是 Roller72 的 KEY2/KEY3、背光和 RS485 RX。
3. host harness 对比：base 在 `hint=board_M5Roller72` 下检测到 Roller72 前执行 1 次 Dial SPI probe；head 执行 0 次 Dial probe、1 次 Roller72 probe，仍返回 board 37。
4. `node cli/spec.js check`、`npm test`（233 pass / 5 skipped / 0 fail）、`sh test/board_detect/run.sh`（34/34）在 base 与 head 均通过；`npm run generate` 后工作区洁净，生成声明集合仅新增两条约束边。
5. 文档移除 `Verification status` 与 #471 正文所述实机测试一致；本机未做硬件验证。

## 关键证据

- `evidence/ordering-harness.txt`：base/head 检测顺序对比。
- `evidence/catalog-check-{base,head}.txt`、`evidence/node-tests-{base,head}.txt`、`evidence/host-tests-{base,head}.txt`：主机门禁对照。
- `evidence/generate-clean.txt`、`evidence/generated-header-diff.txt`：生成物洁净与声明集合对比。
- `evidence/device-profiles.txt`、`evidence/environment.txt`：虚拟设备目录与运行环境。
- `code/roller72_order.cpp`：可重建的 host 顺序复现程序。

## 文件

- `report.md`：完整评审报告
- `run.json`：结构化记录
- `evidence/`：PR diff、环境、主机测试、生成物与源码摘录
- `code/`：host 顺序复现程序

## 未覆盖项

- Roller72 与 Dial 实机启动检测：`NOT RUN`（无对应实机）。
- 虚拟设备验证：`NOT RUN`（虚拟设备目录 45 个 profile 无 Roller72；Dial profile 无法执行 Roller72 检测顺序路径）。
- Dial 上 Port B（G1/G2）被新增前置的 `roller72_detector` I2C ACK 扫描影响、以及第二来源器件误触发风险：仅代码级分析，需实机确认。
