# M5GFX #487：Touch_ST7123 INT 门控、10 ms 限速与单事务读取评审

- 日期：2026-12-31（UTC）
- 结果：`PARTIAL`
- 工作类型：`pr_review`
- 条目：[m5stack/M5GFX#487](https://github.com/m5stack/M5GFX/pull/487)
- 作者：ainyan03（英文）
- 状态：评审时 OPEN、0 条评论、0 条 review、未被 m5agent 回复
- PR head：`7e0ca26ffbc35161d9fd4aee8108b020cffe243c`
- base：`develop` `376520f80092234328d69692982a8bb42d29b811`

## 1. 背景

PR 针对 Tab5 ST7121/ST7123 触摸驱动 `Touch_ST7123` 提出三项改动，关联 #486 的空闲鬼点与轮询
间隔问题：

1. `init()` 将 `pin_int` 配置为输入；空闲（`_last_count == 0`）且 `pin_int >= 0` 且 INT 高时
   跳过 I2C 读取；按下期间（`_last_count > 0`）达到最小间隔后继续轮询，不依赖 INT 电平。
2. 用 `min_poll_interval_ms = 10` 与 `lgfx::millis()` 限制 I2C 读取间隔，窗口内返回缓存触点
   （最多请求数量），同时缓存全部活动触点。
3. `_read_fw_info()` 缓存 `max_touches`（1..10 之外回退 10）；`getTouchRaw()` 从 `0x0010`
   一次事务读取 `4 + 7 * max_touches` 字节（10 点 74 字节），解析 `adv_info.with_coord` 和
   坐标表；`max_touches` 未缓存时先查询一次 `0x0009`。

作者在正文给出两台实机 Tab5（ST7121 FW 01、ST7123 FW 03）的测量：
- 首次触摸后 `adv_info.with_coord` 一直保持 `0x08`，空闲原驱动每次 `getTouchRaw()` 做 3 次
  I2C 事务约 2.20 ms；
- 修改后空闲 INT 高时 0 次 I2C，`pin_int = -1` 时 2 ms 调用周期 3 s 内 300/1500 次读取
  （最小间隔约 10.0 ms）；3 s 按压/拖动/抬起 0 丢帧；
- 本机两台 Tab5 在未加载条件下未复现空闲鬼点，鬼点抑制为基于消除空闲轮询与 ≥10 ms 间隔的
  推断，非直接复现。

## 2. 源码核对（code-level verification）

### 2.1 改动文件

- `src/lgfx/v1/platforms/esp32p4/Touch_ST7123.hpp`：新增 `min_poll_interval_ms = 10`、
  `_last_update`、`_last_points[10]`、`_last_count`、`_max_touches`、`_has_last_update`。
- `src/lgfx/v1/platforms/esp32p4/Touch_ST7123.inl`：新增 `<cstring>`、`ST7123_ADV_INFO_REG`；
  `init()` 配置 `pin_int` 输入并清理缓存；`getTouchRaw()` 重写。

### 2.2 运行逻辑核对

- 空闲门控先于缓存判断：`_last_count == 0 && _cfg.pin_int >= 0 && lgfx::gpio_in(_cfg.pin_int)`
  为真时直接返回 0；`gpio_in` 在 ESP32 平台上返回高电平时为 `true`
  （`src/lgfx/v1/platforms/esp32/common.hpp:234`），与「INT 低有效」假设一致。
- 按下期间跳过 INT 门控，避免控制器帧间约 60 us INT 高间隙与漏掉释放脉冲导致假释放/卡按；
  10 ms 限速通过 `msec - _last_update < 10` 判断，`uint32_t` 无符号回绕安全。
- 缓存保存全部活动点到 `_last_points`（`max_touch_points = 10`），返回 min(`_last_count`, `count`)；
  `id` 使用槽位索引，与旧实现一致；`size = area`，`intensity` 仍丢弃。
- 单事务读长度 `4 + 7 * max_touches`；`_max_touches` 由 `_read_fw_info()` 从寄存器 `0x0009`
  读出（结构体读取 `0x0005..0x0009`），越界回退 10；缺失时在首次读取查询 `0x0009` 一次。
- 读取失败：`_last_count = 0`、`_last_update = msec`、`_has_last_update = true`，返回 0，
  不保留旧点。
- 新增 `static_assert(sizeof(touch_report_t) == 7)`、`adv_info_t == 1`、`header_bytes == 4`，
  位域布局错误在编译期暴露。

### 2.3 评审关注点

1. **影响面**：M5GFX 中实例化 `Touch_ST7123` 的板级配置只有 Tab5（`touch_tab5`）与
   `stampp4xhub`（`touch_stampp4xhub`，`int_pin = 2`），位于
   `src/board_detect/m5/esp32p4_construct.inl`。作者只在两台 Tab5 上验证；`stampp4xhub`
   的 INT 引脚接线/极性未实测。任何自定义配置若设置了 `pin_int >= 0` 都会启用空闲 INT 门控。
2. **10 ms 限速与缓存**：对所有调用者无条件生效（包括 `pin_int = -1`）；短于约 10 ms 的
   按下/抬起/坐标变化可能不被观察到（头文件注释已说明）。`millis()` 为 1 ms 粒度且
   `_last_update` 在 I2C 读事务之前记录，若轮询相位跨毫秒边界，实际读起始间隔可略小于
   10 ms（约 9 ms）；如果 #486 的 10 ms 阈值需要严格满足，建议使用 `micros()` 或在读完之后
   更新时间戳。
3. **读取失败语义变化**：旧代码读取失败返回 0 但不改状态；新代码在失败时清 `_last_count = 0`，
   因此一次瞬时 I2C 失败会立即表现为一次释放，并在 INT 为高时停掉后续轮询直到下一次 INT
   拉低（按下期间 INT 约 8 ms 拉低一次，通常能较快恢复）。这与正文「failed reads return 0
   without preserving stale points」一致，但影响需要被知晓。
4. **鬼点抑制**：作者按 #486 的 8 ms 鬼点 / 10-12 ms 无鬼点区间设计，但未直接复现空闲鬼点；
   INT 门控不会过滤控制器已产生的鬼点帧，只是在空闲时减少读取、在按下时把读取间隔限制到
   10 ms。这与 PR 的 Scope & Limits 描述一致。

## 3. 构建与虚拟设备尝试

### 3.1 构建

- 工具链：arduino-cli 1.6.0；Arduino-ESP32 3.3.13；FQBN `esp32:esp32:m5stack_tab5`。
- 同一个探针 `code/pr487_probe.ino` 分别对 base `376520f8` 与 PR head `7e0ca26` 的 M5GFX
  源码构建，均无错误。
- merged 镜像（16 MiB）：
  - base：`818d64d2bf2482d7388b5637f2cc239589d13b8c0e095e6f5d39bb8afe7527cf`
  - PR head：`30d30372c554345fb96c231107326ee43e0952172202b6e12950f435f010e539`

### 3.2 虚拟设备环境

本机 Device Service `GET /api/v1/devices` 返回 `tab5` profile：`supported=true`、
`creatable=true`、`backend_ready=true`、`runtime=esp32sim`、`peripheral_status=partial`、
`display.touch=true`，后端 `esp32sim-esp32p4`（runtime commit `ae609f38`，
board `m5stack-tab5-auto`）。会话中触摸控制器为 `st7123`。
探针串口确认 `INIT ok=1 board=22 width=720 height=1280 rotation=0`。

### 3.3 base develop 结果

- 空闲轮询（3 s）：4 ms 窗口 748 次调用、11 ms 窗口 273 次调用，均 0 帧；每次调用约
  2.21 ms（三次 I2C 读取）。
- 注入中心 tap `(310,608)`：11 ms 轮询 11 帧，坐标 `(310,608,size=20,id=0)`，
  release 在 308 ms；控制器报告 acknowledged 2/2。
- 注入边缘 tap `(0,650)`：4 ms 轮询 30 帧，坐标精确；release 在 244 ms；acknowledged 2/2。
- 注入边缘 1 s hold `(0,650)`：11 ms 轮询 91 帧，release 在 1199 ms。

### 3.4 PR head 结果

- 空闲轮询（3 s）：4 ms 窗口 750 次调用、11 ms 窗口 273 次调用，均 0 帧；每次调用
  0-1 us，无 I2C 事务（INT 门控生效）。
- 注入中心 tap `(310,608)`（11 ms 轮询）：0 帧、0 点；窗口内约 10 次慢调用（最大
  1849 us），控制器报告 `reports=2, acknowledged=0`。
- 注入边缘 tap `(0,650)`（4 ms 轮询）：0 帧、0 点；同样约 10 次慢调用，
  `acknowledged=0`。
- observe：PR head 在虚拟 Tab5 上不能返回任何触点，注入报告未被确认。

### 3.5 根因定位（模拟器模型限制）

用本地驱动诊断副本在首读（`0x0010`，长度 39 字节，因模拟器 `0x0009=5`）返回
`adv=0x08` 且坐标为 0 时，额外执行 `0x0009` 单读与 `0x0014` 7 字节读取：

- `0x0009` 返回 5；`0x0010` 返回 `0x08`；`0x0014` 7 字节返回
  `81 36 02 60 14 14 00`（x=310, y=608, area=20, intensity=20），可见触点报告本身有效；
- 紧接其后的 `0x0010` 39 字节单事务读取开始返回 `b4=0x81` 等坐标字节。

对照 esp32sim 的 Tab5 ST7123 模型实现：其 `Sitronix::start(read)` 只有在事务起始指针等于
`0x0014` 时才从当前触点状态刷新 35 字节报告缓冲；寄存器 `0x0010` 恒返回 `0x08`，
`0x0009` 恒返回 `5`。因此任何从 `0x0010` 开始、期望一次拿到状态+坐标的读事务在模型中只会
读到状态位和旧的零坐标缓冲。该限制与实机行为不一致：#486 报告者与 PR 作者都在实机上使用过
从 `0x0010` 开始的 74 字节单读。

结论：本机虚拟设备无法验证此 PR 的核心单事务读取；需要更新 esp32sim 的 Tab5 ST7123 模型
（支持从 `0x0010` 起的连续寄存器块读取，或按寄存器地址正确拼接）后才能做虚拟设备回归。
模拟器也没有 #486 的空闲扫描/鬼点模型，因此鬼点抑制同样无法在该 profile 上验证。

## 4. 未覆盖项与边界

- `hardware validation`：`NOT RUN`；无法复核作者在 ST7121 FW 01 / ST7123 FW 03 两台 Tab5 上
  的测量，也无法确认 StampP4XHub 的 INT 行为。
- 虚拟设备验证单事务读取：被模拟器模型限制阻塞（见 3.5），`NOT RUN`。
- #486 鬼点抑制的运行时验证：`NOT RUN`（无实机、模拟器无鬼点源）。
- ESP-IDF 与其他 Arduino 版本构建矩阵：`NOT RUN`（仅本地 Arduino-ESP32 3.3.13 构建；
  作者报告其本地矩阵 0 警告）。
- 10 ms 缓存在真实键盘/高频调用负载下的可感知延迟：未测。
