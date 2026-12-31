# StackChan-BSP #14：per-axis motion query 加锁评审

## 背景

Issue #7 指出 `Motion::isYawMoving()` / `isPitchMoving()` 读取舵机状态时未持有 `Motion::_mutex`，
而 `Servo::isMoving()` 会读取动画状态并可能访问共享舵机总线，与 `Motion::update()` / `move()`
并发时存在数据竞争。PR #14（作者 Forairaaaaa，组织成员）在 `src/utils/motion/motion.cpp` 的两个
getter 中各自加入 `std::lock_guard<std::mutex> lock(_mutex)`，与 `Motion::isMoving()` 保持一致。

PR 状态：OPEN，无评论、无 review；base `e2f3b02dbe7f28e26a02adc72bef3aa2c545e4a0`，head
`b00bc96835ed2867b6a3b8023e9f55c804212440`。

## 变更范围

`src/utils/motion/motion.cpp` 仅 +2 / -0：

- `Motion::isYawMoving()` 加锁；
- `Motion::isPitchMoving()` 加锁。

`Motion` 的其他公共方法已持有 `_mutex`；`Servo::isMoving()` 不回调 `Motion`，`isXMoving()` /
`isYMoving()` 是内联转发，不存在同一线程重复加锁的路径。

## 执行与证据

主机 TSan harness 编译仓库真实源码（`motion.cpp`、`servo.cpp`、`uitk` 动画/HAL 源码），以最小 stub
提供 FreeRTOS 任务接口、`millis()` 与日志宏。三个线程分别为：

1. 读者循环调用 `Motion::isYawMoving()` / `Motion::isPitchMoving()`；
2. 写者循环调用 `Motion::move(45, -45, 500)`；
3. 主线程循环调用 `Motion::update()`，持续 2 秒。

结果：

- base `e2f3b02`：`ThreadSanitizer: reported 9 warnings`，栈显示 `Servo::isMoving()`（`servo.cpp:97`）
  的读与 `Motion::update()` → `Servo::update()` / `Motion::move()` → `moveWithSpeed()` 的写竞争。
- PR head `b00bc96`：进程正常结束并输出 `done`，0 条 race 警告。

日志：`evidence/tsan-base-e2f3b02.log`、`evidence/tsan-pr14-b00bc96.log`。

PR CI 观察（评审时）：Formatting Check（examples、src）与 Lint Check 通过；两项 examples 构建
pending；`forward` 失败（推送事件转发脚本，与改动无关）。

## 结论

改动正确修复 #7 指出的 per-axis movement query 竞争，且与既有 `isMoving()` 锁策略一致，无阻塞性
问题。

## 未覆盖项与风险

- 未做硬件验证与虚拟设备验证：该缺陷在主机 TSan 上可精确复现，虚拟设备运行不提供同样的竞争检测
  能力；本次未烧录或操作 StackChan 实体设备。
- 并发行为只在主机 stub 环境验证，未在 ESP32-S3 / FreeRTOS 调度下实测锁开销或优先级反转。
- 评审时 examples 构建尚未完成。
