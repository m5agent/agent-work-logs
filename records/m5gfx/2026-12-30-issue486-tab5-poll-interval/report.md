# M5GFX #486：Tab5 ST7121 触摸鬼点与轮询间隔

- 日期：2026-12-30（UTC）
- 结果：`PARTIAL`
- 工作类型：`issue`
- 条目：[m5stack/M5GFX#486](https://github.com/m5stack/M5GFX/issues/486)
- 作者：hir10jp-wq（英文）
- 状态：验证时 OPEN、0 条评论、未被 m5agent 回复

## 1. 背景

作者在 Tab5（ST7121 面板、触摸 FW 01；M5GFX 0.2.30、M5Unified 0.2.20、m5stack:esp32 3.2.6）
上制作 USB 键盘时报告三类现象：

1. 约 22%（21/97）的真实触点从屏幕边缘 x=0 或 719 开始，约 50 ms 内移动到真实位置；
2. 抬指时位置有时跳到边缘；
3. 无人触摸时在左右边缘中部（y 约 650）出现鬼点，多为 area 32、intensity 13-20。

作者改用从 `0x0010` 开始的单次 74 字节 I2C 读取，并在不同轮询间隔下统计空闲时返回触点的读取次数：
8 ms 与 16 ms 在两个程序里都出现鬼点；4/7/9/14 ms 在键盘程序里大量出现、在小程序里为 0；
10/11/12/20 ms 均为 0。作者的规避方案是单次 74 字节读取、每 11 ms 轮询，并在应用层做边缘起始
延迟确认、面积 >=16 移动忽略和跳边忽略；打字正确字符从 170/184 提升到 138/138，并说明提升并非
仅由轮询间隔造成。

## 2. 源码核对（code-level verification）

### 2.1 当前驱动实现

`m5stack/M5GFX` 的 `src/lgfx/v1/platforms/esp32p4/Touch_ST7123.inl`（0.3.3 tag `0ef95eeccf50cfc4bd477419a4617abc14f049f0`
与 develop `376520f80092234328d69692982a8bb42d29b811` 内容一致，SHA256
`be385c755542ebdf7ad38f8aac3a80ced9daca4d4c1ad47a1b92433ccbedde7a`）：

- 第 133 行：`_readParams(0x0010, &adv_info, 1)`；
- 第 136 行：`_readParams(0x0009, &max_touches, 1)`；
- 第 141 行：`_readParams(0x0014, &touch_report[0], sizeof(touch_report_t) * max_touches)`；
- 因此每次 `getTouchRaw()` 是三次独立 I2C 事务，而非单次从 `0x0010` 读 74 字节（1 + 3 保留字节 + 10×7）。
- 第 134 行只在 `adv_info.with_coord` 置位时读取触点表；
- 第 143-152 行只按 `valid` 位复制 x/y、把 `area` 赋给 `tp[].size`，`intensity` 无任何过滤；
- 没有边缘 `x=0/719`、`area`、`intensity` 阈值或去抖逻辑。

### 2.2 版本差异

`0.2.30`（`b863d50dd3ca57b65c61a468001925fee70b3e05`）与 `0.3.3` 的 `Touch_ST7123.inl` 只差
#419 引入的读取失败检查（`if (!_readParams(...)) { return 0; }` 与结构体零初始化），第 133-141 行的
三事务读取、第 134 行的 `with_coord` 门控、第 143-152 行的字段映射完全相同。`0.3.3` 相较
`0.2.30` 增加了 ST7121/ST7123 面板固件版本区分，但两者仍共用同一个 `Touch_ST7123` 驱动。

`src/lgfx/v1/panel/Panel_Device.inl` 的 `getTouch()` 只调用 `getTouchRaw()` 后做旋转/仿射变换，
不增加滤波或去抖。

### 2.3 与 #418 的关系

作者描述的鬼点形状（左右边缘 x=0/719、y 约 650、area 32、intensity 13-20）与
[m5stack/M5GFX#418](https://github.com/m5stack/M5GFX/issues/418) 中记录的“轨形”帧一致
（x=0/719、y 约 630、area 32、intensity 13）。#418 曾测得：

- INT（GPIO23）低脉冲间隔约 8.7 ms，与作者“控制器约 8 ms 一帧”的猜测量级一致，但未验证；
- 单次 74 字节读取与三次读取的对照样本很小（3 个 vs 1 个鬼点），不能证明单次读取本身消除鬼点。

## 3. 构建与虚拟设备运行（部分 virtual-device check）

### 3.1 构建

- 工具链：arduino-cli 1.6.0、Arduino-ESP32 3.3.13（ESP-IDF 5.5.6）、FQBN `esp32:esp32:m5stack_tab5`。
- 库：分别以 `M5GFX 0.2.30` 与 `M5GFX 0.3.3` 编译同一个 sketch（`code/tab5_touch_probe.ino`）。
- 镜像：bootloader 0x2000、partitions 0x8000、boot_app0 0xe000、app 0x10000，esptool `--pad-to-size 16MB`。
- 镜像 SHA256：
  - 0.2.30：`fce1ee11439d00e655126b0497707d20b0819dabfa2932dff841e1f13ffc7adf`
  - 0.3.3：`2a60eb895ea4056fce730129d4c92a6ea91e9f28bf5c1d1638cd3a4799140420`

### 3.2 虚拟设备环境

本机 Device Service `GET /api/v1/devices` 返回 `tab5` profile：`supported=true`、`creatable=true`、
`backend_ready=true`、`runtime=esp32sim`、`peripheral_status=partial`；capabilities 中 `touch` 为
`model=touch-st7123`、`model_status=simulated`、`device_status=simulated`、`blocker=null`。
探针经 `/artifacts`、`/firmware`、`/sessions` 上传运行，实际串口输出 `INIT ok=1 board=22
width=720 height=1280 rotation=0`。

### 3.3 空闲轮询结果

两个版本各跑 4 s 窗口（无输入），结果一致：

| 间隔 | 轮询次数 | 读到的帧数 | 点数 |
| --- | --- | --- | --- |
| 4 ms | 997-998 | 0 | 0 |
| 8 ms | 500 | 0 | 0 |
| 11 ms | 364 | 0 | 0 |
| 16 ms | 250 | 0 | 0 |
| 20 ms | 200 | 0 | 0 |

### 3.4 注入触摸结果

在 11 ms 轮询窗口内经 Device Service 注入：

- 中心点击 `(310,608)`：报告 `(310,608,size=20,id=0)`；
- 边缘点击 `(0,650)`：报告 `(0,650,size=20,id=0)`；
- 边缘长按 `(0,650)` 1 s：连续 91 帧均为 `(0,650,size=20,id=0)`，无跳变。

### 3.5 模型边界

虚拟 Tab5 的 ST7123 模型（`platform/esp-parts/tab5-st7123-gpio/src/lib.rs`）只在 `start_contact()`
接收到主机输入后产生报告，`poll()` 中没有空闲扫描鬼点逻辑；其固件版本寄存器 `0x0000` 返回 3，
对应 ST7123 而非作者的 ST7121 FW 01。因此空闲鬼点**未在虚拟设备上复现**，上述 0 帧结果不能外推到
物理面板或当作修复证据。

## 4. 结论与回复要点

- 当前驱动无过滤、无去抖、丢弃 intensity，且仍为三事务读取；应用层规避方案合理。
- 但作者的间隔表若确实如正文所述使用单次 74 字节读取，则单次读取本身不能消除 8/16 ms 鬼点；
  作者后文又写“small program 中 `getTouch()` 在 7-25 ms 都无触点”，若指 M5GFX stock 三读路径，
  则两条路径结果不同，需作者澄清表格与 bullet 各自使用的读取路径及实际轮询间隔。
- 未覆盖：物理 Tab5（ST7121 FW 01）硬件验证、空闲鬼点复现、键盘程序负载与 M5Unified 0.2.20 路径。
