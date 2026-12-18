# M5GFX #470: CoreS3 FT6336U FIRMID 0x05 / VENDID 0x02 y coordinate mapping

- 日期：`2026-12-18`
- 结果：`PARTIAL`（code-level verification 确认驱动为 raw 透传、无该身份分支；虚拟 CoreS3 上构建运行了探针，但虚拟模型身份固定且坐标 1:1，无法复现 0x05/0x02 模块的 y 偏移；实机 `NOT RUN`）
- 工作类型：`issue`
- 问题来源：https://github.com/m5stack/M5GFX/issues/470（作者 `Junius00`，英文，OPEN，复核前 0 条评论）
- 源码版本：`m5stack/M5GFX @ 504242a08f9f0518455596316cd83e92c66aeb10`（0.3.1）；历史触摸识别表见 `be0a2da`（0.2.27），在 `69f163c`（0.2.30）改为面板自探测；`espressif/esp-bsp` master 的 CoreS3 `bsp_display.c` 同样只用 FIRMID 0x10/0x12 选择 ILI9342C/ILI9342E 面板初始化
- 环境：macOS arm64；`arduino-cli 1.6.0`；`m5stack:esp32 3.3.10-a`；M5Unified 0.3.1；本机 Device Service 的 `cores3` profile（`esp32sim`，320×240，FT5x06 触摸模型）

## 结论

报告中的 y 误差模式（顶部约 +2 px、向下增大到约 +15 px，底部 20–30 px 饱和在
y=239）不能归因于 M5GFX 的 FIRMID/VENDID 查表或坐标缩放：0.3.1 已没有
`initPanelByTouchVersion`，Touch_FT5x06 的 `getTouchRaw()` 把控制器 0x03–0x06 的
原始 x/y 原样返回，CoreS3 的配置固定为 x 0–319 / y 0–239，之后只做一次线性
仿射映射和旋转。历史表只列过 VENDID 0x11、FIRMID 0x10/0x12，且因为不同批次触摸
固件 tuple 本来就会变化，0.2.30 已删除触摸身份查表；Espressif BSP 也只把 0x10/0x12
用于面板初始化，不参与触摸坐标映射。

虚拟 CoreS3 上构建并运行了 0.3.1 探针：注入 y=20/72/120/173/216/238 时
`getTouchRaw` 与 `getTouch` 都逐点等于注入值，配置也在串口打印为 y_max=239；
虚拟模型报告的 FIRMID 为 0x00、VENDID 为 0x11（不是 0x05/0x02），且没有非均匀 y
几何模型，所以虚拟设备只能证明默认路径为 1:1 透传，不能复现报告的模块行为。

M5GFX 与 esp-bsp 中都不包含触摸控制器固件更新，也没有针对 FIRMID 0x05 / VENDID 0x02
的校准表。四角/仿射校准 API 可以重新映射非饱和区的线性误差，但无法恢复原始值已经
恒为 239 的底部 20–30 px 区域；该模块是否为 M5Stack 已知料件以及是否有供应商触摸
固件更新，需要 M5Stack 支持/硬件侧确认（可请作者提供面板/触摸排线标签、批次与订单信息）。

## 关键证据

- 源码：`src/M5GFX.cpp:494-527`（CoreS3 触摸配置 x_max=319 / y_max=239）；
  `src/lgfx/v1/touch/Touch_FT5x06.inl:142-183`（raw x/y 直接取值，无身份过滤）；
  `src/lgfx/v1/panel/Panel_Device.inl:408-...` 与 `:503-525`（0..x_max/0..y_max
  四角线性校准与仿射变换）；0.3.1 源码中没有 `initPanelByTouchVersion` 或 FIRMID 分支。
- 历史：`be0a2da` 的常量表为 VENDID 0x11、FIRMID 0x10（ILI9342C）/ 0x12（ILI9342E）；
  `69f163c`（PR #296，0.2.30）改为读取 LCD 控制器寄存器；#276 中维护者说明曾见三种
  不同触摸 tuple。可参见 `evidence/source-excerpts.txt`。
- 构建：`m5stack:esp32:m5stack_cores3`，merged 镜像 619,184 B，SHA256
  `1b483783ac67fcf77cf0ffeb905aa1ad599005de66384d19205536b8fe23209a`。
- 虚拟运行：会话 `3dab5a5b50cc484dbdbfdc627dd92092`；串口显示
  `PROBE_START board=10 w=320 h=240`、`ID CIPHER=0x55 FIRMID=0x00 VENDID=0x11`、
  `CFG addr=0x38 x_min=0 x_max=319 y_min=0 y_max=239 offset_rotation=0`，
  6 个注入点全部 `raw==conv==注入坐标`；首帧见 `evidence/frame-esp32sim.png`。
- 已发唯一一条英文回复：<https://github.com/m5stack/M5GFX/issues/470#issuecomment-7829811778>；issue 保持 OPEN，评论数 1。

## 文件

- `report.md`：完整分析与边界
- `run.json`：结构化记录
- `evidence/`：虚拟串口日志、结果 JSON、首帧、源码摘录
- `code/`：最小 sketch 与 Device Service 采集脚本（通过 `DEVICE_SERVICE_API` 指定服务）

## 未覆盖项

- 实机 CoreS3 / 该 FIRMID 0x05、VENDID 0x02 模块：`NOT RUN`（本机无实机）。
- 虚拟设备复现该误差：`NOT RUN`（虚拟模型身份固定为 FIRMID 0x00 / VENDID 0x11，
  且触摸坐标 1:1 映射，没有报告模块的 y 缩放与底部饱和几何）。
- 触摸固件/配置更新是否存在：未在 M5GFX 或 esp-bsp 中找到；供应商侧资料未核实。
- 校准能否在实机上把底部饱和区恢复到可用精度：未验证；线性映射无法区分饱和区内的位置。
