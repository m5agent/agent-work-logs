# m5stack/StackChan-BSP #14 per-axis motion query 加锁评审

- 日期：`2026-12-31`
- 结果：`PASS`（host-level test：ThreadSanitizer 对照复现 base 9 races → PR head 0 races；`hardware validation` 与 `virtual-device validation` NOT RUN）
- 工作类型：`pr_review`
- 问题来源：<https://github.com/m5stack/StackChan-BSP/pull/14>（作者 Forairaaaaa，组织成员，OPEN，无既有评论；Refs #7）
- 源码版本：PR head `b00bc96835ed2867b6a3b8023e9f55c804212440`，base `e2f3b02dbe7f28e26a02adc72bef3aa2c545e4a0`；1 个文件 +2 / -0
- 环境：macOS arm64 host（Apple clang 21.0.0），ThreadSanitizer；stub FreeRTOS/Arduino 头文件

## 结论

PR 仅在 `Motion::isYawMoving()` 和 `Motion::isPitchMoving()` 中加入与 `Motion::isMoving()` 相同的
`std::lock_guard<std::mutex> lock(_mutex)`，与 #7 中确认的缺陷完全一致，未发现阻塞问题。

用真实 `motion.cpp` / `servo.cpp` / `uitk` 源码构建主机 TSan harness：base `e2f3b02` 复现 9 次
data race（`Servo::isMoving()` 的 `_angle_anim.done()` 读与 `Motion::update()` / `Motion::move()`
写入竞争），PR head `b00bc96` 为 0 races。新增锁不会递归调用 `Motion` 的加锁方法，未发现死锁路径。
PR CI 的 Formatting/Lint 已通过；examples 构建当次为 pending；`forward` workflow 失败是分支推送
同步相关动作，与改动文件无关。

## 关键证据

- 主机 TSan（base）：`evidence/tsan-base-e2f3b02.log`，9 处 `WARNING: ThreadSanitizer: data race`。
- 主机 TSan（PR head）：`evidence/tsan-pr14-b00bc96.log`，仅 `done`，0 races。
- 摘要：`evidence/tsan-summary.txt`；PR 元数据：`evidence/pr-metadata.json`；CI：`evidence/pr-checks.txt`。

## 文件

- `report.md`：完整评审记录
- `run.json`：结构化记录
- `evidence/`：TSan 日志、PR 元数据与 CI 结果
- `patches/0001-motion-lock-per-axis-queries.patch`：PR 改动，可对 base `e2f3b02` 通过 `git apply --check`
- `code/`：可重建的 TSan harness（stub 头文件、`harness.cpp`、`run_tsan.sh`）

## 未覆盖项

- `hardware validation`：NOT RUN；未连接 StackChan 实机。
- `virtual-device validation`：NOT RUN；该缺陷是主机可检测的 C++ data race，虚拟设备运行不带 TSan 插桩，
  且本次不需要靠屏幕或舵机行为判定；`stackchan` profile 存在但未用于本次复现。
- examples 的 ESP32-S3 构建在查看时仍为 pending，未等待其完成。
