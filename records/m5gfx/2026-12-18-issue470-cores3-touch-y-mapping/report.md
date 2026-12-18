# M5GFX #470 分析报告

## 问题与现象

`m5stack/M5GFX#470`（作者 `Junius00`，英文，OPEN）报告两台 CoreS3 的触摸 y 坐标偏大
（“reads too low”）：顶部约 +2 px，向下增大到约 +15 px；底部 20–30 px 点击时
`getTouchRaw` 恒读 y=239。x 没有一致误差。两台都报告 FT6336U
`CIPHER 0x64`、`FIRMID 0x05`、`VENDID 0x02`（寄存器 0xA3/0xA6/0xA8），
使用 M5GFX 0.3.1 / ESP-IDF v6.0.3，并在 `esp_lcd_touch_ft5x06` 路径上测到相同现象。
问题询问该 tuple 是否是已知 CoreS3 触摸模块，以及是否有触摸固件或配置更新可修正
y 映射。

## 源码核查

### M5GFX 0.3.1（`504242a08f9f0518455596316cd83e92c66aeb10`）

- `src/M5GFX.cpp:494-527`：`Touch_M5StackCoreS3` 继承 `Touch_FT5x06`，配置固定为
  `x_min=0 / x_max=319 / y_min=0 / y_max=239`、I2C 地址 0x38、端口 1、引脚 12/11。
  该类的 `getTouchRaw()` 只在 INT 有效时调用基类读取，并在读不到触点时清 AW9523
  INT；没有按 FIRMID/VENDID 分支。
- `src/lgfx/v1/touch/Touch_FT5x06.inl:142-183`：`getTouchRaw()` 从触摸控制器读取
  坐标字节，`tp[idx].x`/`tp[idx].y` 直接取 0x03–0x06 的 12 位原始值，不做范围
  裁剪、比例换算或固件身份判断；`_check_init()` 只要求读取成功且 vendor 字节非零。
- `src/lgfx/v1/panel/Panel_Device.inl:408-...`：`touchCalibrate()` 用触摸配置的四个
  角 (x_min/y_min/x_min/y_max/x_max/y_min/x_max/y_max) 生成线性校准矩阵；
  `:503-525` 的 `convertRawXY()` 只应用该仿射变换和旋转/翻转。
- 0.3.1 源码中没有 `initPanelByTouchVersion`、FIRMID 或 VENDID 常量。
- 历史版本（`be0a2da`，0.2.27）曾有：
  `ft5x06_ili9342c_firmid = 0x10`、`ft5x06_ili9342e_firmid = 0x12`、
  `ft5x06_m5stack_vendor = 0x11`；该表只用于选择 ILI9342C/ILI9342E 面板初始化，
  不用于触摸坐标校准。PR #296（`69f163c`，0.2.30）改为直接探测 LCD 控制器，
  #276 中维护者说明曾有三种不同触摸 tuple 出现在 ILI9342C 机器上，因此删除查表。

### Espressif esp-bsp（master）

- `bsp/m5stack_core_s3/src/bsp_display.c`：`BSP_FT5X06_ILI9342C_FIRMID=0x10`、
  `BSP_FT5X06_ILI9342E_FIRMID=0x12`，`bsp_get_board_version()` 只把 FIRMID 用于选择
  面板初始化（board_ver 1=ILI9342C，2=ILI9342E），失败时回退 ILI9342C。
- `components/lcd_touch/esp_lcd_touch_ft5x06/esp_lcd_touch_ft5x06.c`：初始化写入
  触摸阈值/周期寄存器，读取时把 0x03–0x06 的原始 x/y 直接写入 `data.coords`，
  `get_xy()` 原样返回；同样没有 FIRMID/VENDID 校准或检查。

### 对报告问题的含义

- 两个独立栈都把控制器原始坐标作为基础值，因此两条路径看到相同 y 偏差符合预期，
  不能据此定位哪一个驱动有回归。
- M5GFX 中不存在 FIRMID 0x05 / VENDID 0x02 的识别、校准表或触摸固件更新。
- 报告的现象是非均匀线性增益误差并在 y=239 饱和，指向该触摸模块/面板的有效区域
  映射或几何差异，而不是 M5GFX 的固定偏移。仅凭仓库资料无法确认这个 tuple 是
  M5Stack 正式料件、替代料还是维修替换屏，也不能提供供应商触摸固件。
- M5GFX 的 `calibrateTouch()` / `setTouchCalibrate()`（`src/lgfx/v1/LGFXBase.hpp`）
  或面板仿射校准可以重新映射非饱和区的线性误差，但如果控制器在底部 20–30 px 已经
  恒返回 239，线性校准无法区分该区间内的位置，也无法恢复该区域。

## 虚拟设备运行

在 Device Service 实时设备列表中 `cores3` 为 `creatable=true`、
`peripheral_status=simulated`、`display=320x240 touch=true`，因此构建了最小探针并运行。

- 工具链：`arduino-cli 1.6.0`，FQBN `m5stack:esp32:m5stack_cores3`，
  `m5stack:esp32 3.3.10-a`，M5Unified 0.3.1，M5GFX 0.3.1（`504242a`）。
- 探针：读取 0xA3/0xA6/0xA8（单寄存器与从 0xA3 起 6 字节 burst），打印 M5GFX
  触摸配置，然后每 100 ms 打印 `getTouchRaw` 与 `getTouch`。
- 镜像：619,184 B，SHA256
  `1b483783ac67fcf77cf0ffeb905aa1ad599005de66384d19205536b8fe23209a`。
- 会话：`3dab5a5b50cc484dbdbfdc627dd92092`，`cores3` / `esp32sim`。
- 串口关键行：
  - `PROBE_START board=10 w=320 h=240`
  - `ID CIPHER=0x55 FIRMID=0x00 VENDID=0x11`
  - `IDBURST 55 00 00 00 00 11`
  - `CFG addr=0x38 x_min=0 x_max=319 y_min=0 y_max=239 offset_rotation=0`
  - `DRAWN`
- 注入点（down 后等待约 450 ms、采样串口，再 up）：
  `(160,20)`、`(160,72)`、`(80,120)`、`(160,173)`、`(240,216)`、`(160,238)`；
  每次串口都打印 `raw==conv==注入坐标`（例如 `raw=160,72 conv=160,72`）。

结论边界：虚拟模型提供一个固定的通用 M5Stack 身份（FIRMID 0x00 / VENDID 0x11），
并把注入坐标 1:1 映射到原始与转换坐标；它没有 FIRMID 0x05 / VENDID 0x02 模块身份，
也没有该模块的 y 比例/饱和模型。因此这次虚拟运行只能验证 0.3.1 的默认透传与配置，
不能复现报告的硬件误差，最终证据等级仍为 code-level verification。

## 未覆盖项与风险

- 实机 CoreS3 与 FIRMID 0x05 / VENDID 0x02 触摸模块：`NOT RUN`（本机无实机）。
- 虚拟设备复现报告的 y 误差：`NOT RUN`（模型无该模块身份与几何）。
- 该 tuple 是否已知料件、是否存在触摸供应商固件/配置更新：仓库中无记录，
  需 M5Stack 支持/硬件侧确认；建议向作者索取面板/触摸排线标签与批次信息。
- 校准后的实机效果未验证；底部原始值饱和区无法通过线性校准恢复。
- 未修改 M5GFX 源码或触摸模型。
