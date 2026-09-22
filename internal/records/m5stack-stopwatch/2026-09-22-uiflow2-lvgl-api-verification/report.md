# UIFlow2 接口与 LVGL 全量实测报告（更新固件 / 更新 Skill 后复测）

## 1. 任务背景与目标

固件与 `uiflow2-coder` skill 均已更新，需要在真机上重新全量验证 UIFlow2 接口，
重点覆盖：细粒度 API 参数、显示与字体参数、以及固件内置 LVGL 的全面测试；
并说明已验证与未验证项。

## 2. 环境与自证

| 项 | 值 |
| --- | --- |
| 板卡 | M5Stack StopWatch（`_build='M5STACK_StopWatch'`，ESP32-S3R8） |
| MicroPython | 1.27.0（`3.4.0; MicroPython 78ff170de9-dirty on 2026-09-22`，mpy 11014） |
| UIFlow2 | v2.5.3（reset 后启动横幅确认） |
| LVGL | 9.3.0（`lv.version_major/minor/patch()`） |
| 显示屏 | 468 x 468，16 bpp，圆屏，非 EPD |
| m5ui 控件类 | 28 个（与 skill 文档列表一致） |
| LVGL 顶层符号 | 605 个 |
| Skill 版本 | 2026-09-22 更新（文档 356 → 367 篇，新增 `docs/widgets/`） |

执行入口：Device Test Center `repl_exec`（taskless 命令）；测试脚本见 `code/`。

## 3. 执行方法与工具链问题

### 3.1 `repl_exec` 大载荷静默丢字节（本轮再次复现，且已量化）
发送 `s='A'*N; print(len(s))`：

| N | 设备实际收到 |
| --- | --- |
| 100 / 200 / 300 | 完整 |
| 400 | 390 / 329 / 369 / 510（间歇） |
| 500 | 393 / 399 / 466（3/3 损坏） |
| 700 / 1000 / 2000 / 3000 | 597 / 779 / 1531 / 1703 |

base64 分片：250 字符 4/4 成功；300 字符 2/4 成功；**单次 payload 总长超过约 400 字符几乎必坏**。
症状为随机行号 `SyntaxError`、`ValueError: incorrect padding`，或“语法正确但内容变短”。
根因指向 `app_repl_exec()` 单次 `target_io_monitor_write()` 写入整段代码，无分片节奏、无握手、无校验。
**本次所有体积较大的测试均改为“≤200 字符 base64 分片 + 逐片长度校验 + 片上拼接后 exec”**（见 `code/upl2.py`），
累计 2.5–7.2 KB 载荷可稳定执行。

### 3.2 `not_micropython` 高发
`enter_raw_repl()` 仅等待友好 REPL 提示符 1500 ms × 2 次。DUT 忙于运行 UIFlow 应用时，
命令以 `ESP_ERR_NOT_FOUND` 失败（突发时约 30%–60%）。skill 写“不要盲重试”，
但真机上必须配合有界重试（本次重试 3–12 次，间隔 1–1.5 s）。

### 3.3 Skill 推荐的分片尺寸超出可靠上限
`uiflow-code-test` 建议“512–1000 bytes before base64”，换算后 683–1333 字符，
是实测可靠上限（约 300–400 字符总长）的 2–4 倍；照此实现每片都会损坏。
建议改为 **原始 ≤100–150 字节/片**，并要求设备端先校验 `len(chunk)` 再落盘。

### 3.4 设备被脚本挂死后需要 reset 才能恢复
未初始化 LVGL 就使用 LVGL 对象（见 5.1）会让 `repl_exec` 阻塞超时，
设备无任何输出、也不重启，只能通过一次 DUT reset 恢复。
本次为此执行了一次 reset（reset 后确认启动横幅正常）。

## 4. 已验证通过项（真机 PASS）

### 4.1 显示与字体（重点）
- **M5.Lcd.FONTS 全部 22 个字体**逐个 `setFont` + `drawString` + `textWidth` + `fontHeight`，全部通过；
  文档中的“弃用字体 → 替代字体”映射在真机上全部成立（DejaVu9≡Montserrat12、DejaVu12≡Montserrat14、
  DejaVu18≡Montserrat18、DejaVu24≡Montserrat24、DejaVu40≡Montserrat40、DejaVu56≡Montserrat44、
  DejaVu72≡Montserrat48、EFontCN24/JA24/KR24≡AlibabaPuHuiTiCN24/SansJA24/SansKR24）。
- **CJK 渲染**：中文（AlibabaPuHuiTiCN24 / EFontCN24）、日文、韩文均正确渲染并给出 textWidth。
- **LVGL 字体**：`lv.font_montserrat_12/14/16/18/24/40/44/48` 与
  `AlibabaPuHuiTi_CN24 / AlibabaSans_JP24 / AlibabaSans_KR24` 全部可用于 `lv.label`，实测自测宽高。
- **显示参数**：rotation 0–3；`setColorDepth(16/8/24)` 与 `getColorDepth` 一致；
  `setBrightness/getBrightness`（Display、Lcd、Widgets 三处入口）；`setTextSize/setTextScroll/setCursor/getCursor`；
  `drawString / drawCenterString / drawRightString`。
- **绘图 API（38 项）**：drawPixel/Pixels、draw|fillCircle、draw|fillEllipse、draw|fillEllipseArc、
  draw|fillRect、draw|fillRoundRect、draw|fillTriangle、draw|fillArc、drawLine、drawQR、
  drawImage/drawPng/drawJpg/drawBmp、newCanvas、startWrite/endWrite、print/printf。
- **M5.Display.newCanvas** 以 bpp=2/8/16/24 创建并 `push()` 全部成功。
- **M5.Widgets**：setRotation/fillScreen/setBrightness/Label(含 setText)/Circle/Rectangle。
- 视觉确认：白屏与 m5ui 场景可被摄像头区分（画质差，仅作粗确认）。

### 4.2 m5ui 控件（28 类）
- 28 个控件类全部可按文档构造参数实例化；逐条 `hasattr` 比对文档方法名。
- 详细参数矩阵已执行：Label（11 种字体 + 文本色/背景/透明度/圆角/阴影/对齐 9 种/尺寸/标志/状态）、
  Button（尺寸/圆角/阴影/按压态/颜色/状态）、Arc（3 种 mode/值/范围/旋转/双色/圆角）、
  Bar（值/范围/最小值/最大值/渐变/圆角/尺寸）、Slider（值/范围/模式/渐变）、
  Switch（状态/方向/尺寸/圆角）、Checkbox（文本/边框/背景/字体）、LED（亮度/颜色/开关/切换/坐标/尺寸）、
  Spinner（三参数颜色/动画参数/尺寸）、Chart（3 种类型、X/Y/Y2 轴全部初始化参数、轴范围、序列增删/隐藏/上色/取值/追加、
  点数、更新模式、分割线、样式尺寸）、Table（单元格读写、行列增删、列宽、坐标、尺寸）、
  Scale（6 种 show_mode、范围/刻度/标签/文字源/线色/线宽/字色/字体）、
  Spinbox（值/范围/格式/步进/value2raw/raw2value）、Roller（2 种模式、选项读写、可见行数、边框色/宽）、
  Dropdown（4 个方向、选项增删清、选中态、索引、高亮、文本）、Calendar（3 种 header 样式、月份、高亮日期、圆角）、
  Canvas（6 种 color_format、批量绘制、所有 draw_*、像素读写）、Image（缩放/旋转/换图/圆角）、
  TextArea（文本增改、占位符、单行、最大长度、密码模式、可接受字符、对齐、字体）、
  Keyboard（8 种 mode、target textarea、popover、按键文本）、ButtonMatrix（全部 CTRL 位、按钮宽度、textarea、索引）、
  List（文本/按钮/层序）、Menu（label/switch/页面/模式头/尺寸）、Msgbox/Win（文本/按钮/关闭按钮/标题/圆角/事件）、
  TabView（增删改标签、激活索引、上下栏位）、Page（背景色/事件/圆角/加载）。
- 事件：`add_event_cb` + 合成 `lv.EVENT.CLICKED` 触发回调成功；按钮回调注册 `BtnA/BtnB.setCallback` 成功。

### 4.3 LVGL（9.3.0）直连测试
- 对象：set_size/pos/x/y、get_width/height/x/y、align、move_foreground/background、invalidate、
  is_visible、get_screen、get_child_count。
- 样式：bg_color/opa、radius、border、outline、shadow、pad_all、margin_all、bg_grad(color/dir/stop)、
  opa/opa_layered、transform_rotation、arc/text/line/image 相关样式、blend_mode、scroll_dir/mode。
- 标志与状态：add/remove/has flag、add/remove/has state。
- 布局：flex（set_flex_flow/set_flex_align/style flex_grow）与 grid（set_grid_dsc_array + set_grid_cell）。
- 动画：`lv.anim_t()` 的 set_var/set_values/set_duration/set_custom_exec_cb/set_path_cb/set_repeat_count/start；
  `lv.anim_count_running()`、`anim_get_timer()`、`anim_delete_all()`、`anim_refr_now()`、`anim_timeline_create()`。
- 定时器：`timer_create / timer_handler / timer_periodic_handler / timer_get_time_until_next` 均存在。
- 事件：`send_event` + 回调 + user_data 成功；`remove_event_cb`。
- 组与输入：`group_create` 与组方法（add_obj/get_obj_count/obj_focus/focus_next…）可用；
  **`indev_active()` 返回 False —— 未注册任何 LVGL 输入设备**。
- 控件（LVGL 原生 22 类构造器均存在）：label/arc/bar/chart/table/canvas/image/button/switch/slider/roller/
  dropdown/textarea/led/line/spinner/checkbox/list/msgbox/keyboard/calendar/tabview；
  实测 label（字体/颜色/对齐/装饰/字距行距/recolor/long_mode）、arc（值/范围/旋转/角度/弧宽/圆角）、
  bar（值/范围/模式/起始值）、chart（类型/点数/序列/数据）、table（单元格）、
  canvas（set_buffer/set_px/fill_bg/get_px）、image（set_src/rotation/scale）。
- 色彩与坐标：`color_hex/color_make/color_white/color_black/color_hsv_to_rgb/color_rgb_to_hsv/pct/dpx`。
- 显示：`display_get_default()`、分辨率 468x468、rotation 0；`screen_active/screen_load/screen_load_anim`。
- 解码器：`bmp_init`、`lodepng_init` 可调用。

### 4.4 硬件接口（新固件复测）
- RTC：`datetime/local_datetime/init/memory/timezone`。
- Power（只读）：getBatteryLevel 100 / getBatteryVoltage 4844 mV / getBatteryCurrent 0 /
  getVBUSVoltage 0 / getExtVoltage(PORT.A) 5272 mV / isCharging False / getUsbOutput False /
  getExtOutput True。
- IMU：`getAccel()` ≈ (-0.033, -0.135, -0.982)、`getGyro()` 有合理输出。
- ALS：返回 0；Touch：`getCount()` 返回 0（无触摸屏）。
- 按钮：`BtnA/BtnB` 9 个查询方法全部存在，`isReleased()` 为 True。
- 扬声器：begin/setVolume/getVolume/setVolumePercentage/getVolumePercentage/tone/isPlaying。
- 麦克风：`record()` 采满 8000 字节，32 个抽样点中 30 个非零。
- 模块可用性：os/time/random/sys/gc/network/socket/requests2/m5ble/m5espnow/umqtt/easysocket/modbus/
  audio(Recorder/Player)/hardware/unit/utility 全部 import 成功；
  camera/image/jpg/dl/code_scanner 按文档（仅 CoreS3）在本板不可导入。
- 网络：STA active=True，isconnected=False（未提供/未使用联网凭据）。

## 5. 问题清单

### 5.1 【高危行为】未初始化 LVGL 就使用 LVGL 会挂死设备
未调用 `m5ui.init()` 时创建 `lv.screen_active()/lv.label()`：命令阻塞超时（>60 s），
无异常、无输出，需 reset DUT 才能恢复。skill 反复建议“优先使用 M5UI/LVGL”，
但没有任何一处说明直接使用 `lv.*` 前必须先初始化，且失败模式是静默阻塞而非报错。
建议：文档增加“直连 LVGL 必须先 `m5ui.init()`（或等价 `lvgl_init`）”的硬性前置条件与失败说明。

### 5.2 文档承诺但运行时缺失/未实现的方法
| 位置 | 文档 | 真机 |
| --- | --- | --- |
| `m5ui/msgbox.md` | `get_text`, `set_text`, `set_long_mode`, `set_shadow`, `unset_shadow` | AttributeError |
| `m5ui/win.md` | 同上 5 个 | AttributeError |
| `m5ui/roller.md` | `event(callback, event, user_data=None)` | 不存在（只有 `add_event_cb`） |
| `m5ui/button.md` | `unset_shadow()`（空章节） | NotImplementedError |
| `m5ui/button.md` | `set_pressed_effect()`（空章节） | NotImplementedError('Wave effect is not implemented yet.') |

### 5.3 参数个数/取值与文档不一致
| 文档 | 真机 | 影响 |
| --- | --- | --- |
| `chart.md`: `hide_series(series)` | 需 2 参数 `(series, hidden)` | 照文档调用 TypeError |
| `spinbox.md`: `value2raw(value)` | 需 3 参数 `(value, digit_count, sep_pos)` | TypeError |
| `scale.md`: 列出 `ROUND_INNER` | `show_mode=lv.scale.MODE.ROUND_INNER(8)` → `KeyError(8)` | 6 种模式中 1 种不可用 |

### 5.4 `hardware.RTC` 仍无 API 文档
StopWatch 文档要求 `from hardware import RTC`，但 `docs/hardware/` 下没有 `rtc.md`
（`docs/unit/rtc.md` 是外接 RTC8563 单元，无关）。`datetime/local_datetime/init/memory/timezone`
六个入口全部无文档。

### 5.5 `Power` 文档缺方法与返回值异常
- 文档未收录但真机存在且示例在用：`getType`、`getVBUSVoltage`、`getExtVoltage`、`getExtCurrent`、
  `getPortVbus`、`getPortCurrent`、`setExtPortBusConfig`。
- `getType()` 返回 `bool`（`True`），不是电源管理类型；
- `getExtCurrent(PORT.A)` 与 `getExtVoltage(PORT.A)` 返回完全相同的数值（本轮均为 5272.0，单位混用不可信）；
- `getPortVbus(PORT.A)` / `getPortCurrent(PORT.A)` 恒返回 `None`。

### 5.6 `Speaker` 音量百分比：setter 双语义未在文档说明
实测：`setVolumePercentage(0.9)→getVolume()=229`；`setVolumePercentage(80)→204`；
`setVolumePercentage(50)→127`；`getVolumePercentage()` 恒返回 0–100（如 128→50.196）。
即 setter 同时接受 `0.0–1.0`（比例）与 `0–100`（百分比）两种写法，getter 只返回 0–100；
文档只写“0%–100%”，而 StopWatch 例程使用 0.8/0.9。建议文档明确双语义。

### 5.7 `Speaker` 示例引用的 WAV 在 StopWatch 固件不存在
`hardware/speaker.md` 使用 `/flash/res/audio/poweron_2_5s.wav`；
真机 `/flash/res/audio/` 仅含 `README.md`，调用返回 `OSError(2)`。
（可用 `audio.Recorder` 录制后 `Player` 回放替代，该路径已验证。）

### 5.8 支持列表仍不含 StopWatch
`hardware/button.md`、`imu.md`、`speaker.md`、`mic.md`、`display.md` 的支持表均未出现 StopWatch，
但真机上按键、IMU、扬声器、麦克风、显示全部可用；反向地 `M5.Als` 属性存在却恒返回 0。
支持表按“未列出 ≠ 不支持”修正，或补全行。StopWatch 文档也仍无引脚/Grove 说明，
导致 I2C/ADC/PWM/Unit 类示例无法在不猜引脚的前提下落地。

### 5.9 两套同名 Canvas 语义冲突
`M5.Display.newCanvas()` 返回的 Canvas 具备 `drawPng/drawJpg/drawBmp/drawQR/newCanvas/push`；
`m5ui.M5Canvas` 具备 `draw_rect/draw_arc/draw_line/draw_label/draw_triangle/begin_draw/end_draw/set_px`。
两者同名但方法集不相交，文档分处两篇且无交叉提示，极易互相套用而报 AttributeError。

### 5.10 LVGL 直连的绑定细节缺乏文档
- 控件枚举挂在类命名空间：`lv.label.LONG_MODE`、`lv.arc.MODE`、`lv.bar.MODE`、`lv.chart.TYPE`、
  `lv.table.CELL_CTRL`、`lv.image.ALIGN`、`lv.roller.MODE`、`lv.slider.MODE`；
  不存在 `lv.LABEL` / `lv.ANIM` / `lv.IMAGE_ALIGN`；`lv.label.LONG_MODE` 的取值是 `DOTS` 而非 `DOT`。
- 低层函数需要显式参数：`lv.text_get_size(label, font, letter_space, line_space, max_width, ...)`（7 参数）、
  `lv.chart.set_series_values(series, values, count)`（3 参数）、`lv.fs_get_letters(buffer)`（需 1 个 buffer）。
- `lv.anim_t` 用 `set_duration()`（无 `set_time()`）。
- 未导出 `set_style_transform_zoom`（可用 `set_style_transform_scale_x/y`）。
- `indev_active()` 为 False：本板无 LVGL 输入设备，LVGL 控件不能通过触摸/指针获得真实输入，
  只能靠 `send_event()` 或 M5 按键回调驱动。
- `lv.image().set_src("/flash/res/img/uiflow.png")` 实测 0x0（未解码），而 `m5ui.M5Image` 同一文件为 44x44；
  LVGL 侧文件图片是否可用存疑（`fs_get_letters` 返回 `S`，但按 `S:`/`A:`/裸路径均未成功）。
- `lv.pct(50)` 返回 536870962（LV_COORD 编码值）、`lv.dpx(10)` 返回 8（按 DPI 缩放），需在文档中解释。

### 5.11 设备启动期 I2C 报错（观察项）
reset 后启动日志出现 `E (2125) i2c.master: this port has not been initialized, please initialize it first`，
随后正常进入 UIFlow2 v2.5.3。未定位根因，仅记录现象。

## 6. 相对上一轮结论的更正

| 上一轮结论 | 本轮复测结论 |
| --- | --- |
| StopWatch 示例 `rtc.init()` 参数顺序错误 | **更正：顺序正确**。实测 `init=(年,月,日,时,分,秒,星期,微秒)`；示例仅星期值 339 越界且被忽略 |
| `Speaker.setVolumePercentage` 单位自相矛盾导致“设了没声” | **更正：新固件已一致**。setter 接受比例或百分比，getter 返回 0–100；文档仅需补充比例写法 |
| `led.md` 用 `M5Led` 导致 ImportError | **已修复**：文档现统一为 `M5LED` |
| `scale.md` 参数表写 `mode` | **已修复**：现为 `show_mode` |
| `image.md` 示例路径 `defalut.jpg` | **已修复**：现使用 `uiflow.jpg/png`、`default.jpg` |
| `roller.md` 的 `event` | **未修复**：仍保留且真机不存在 |

## 7. 优化建议

1. **skill 内增加 LVGL 专章**（当前完全没有）：初始化前置条件、枚举命名空间、控件构造器清单、
   anim/timer/event/group/indev 用法、`dpx/pct` 语义、以及“无 indev 时如何驱动交互”。
2. **文档方法表与固件做自动比对**：解析 `docs/**/*.md` 的 `### \`method\`` 与真机 `hasattr`，
   把本次 5.2/5.3 类缺陷纳入 CI（本轮 12 条可直接自动发现）。
3. **示例可执行性校验**：`controllers/*.md`、`hardware/speaker.md` 等示例在真机跑一遍，
   可拦住 WAV 路径、参数个数、`ROUND_INNER` 这类问题。
4. **统一 Canvas 命名或加显式互斥说明**（5.9）。
5. **中台侧**：把 REPL 代码写入分片化（≤256 字节 + 短延时）并返回 `bytes_sent/expected`，
   或提供带 CRC 的 `put_file`；`ENTER_RAW_TIMEOUT` 1500 ms → 5000 ms 并增加重试。
6. **Skill 分片建议改为 ≤100–150 字节/片**，并给出“逐片长度校验 + 重试 + 片上拼接”的标准模板。
7. **支持表按真机刷新**，并为每块板补充最小引脚表（Grove/I2C/ADC 可用脚）。

## 8. 未覆盖项与风险

| 未覆盖 | 原因 |
| --- | --- |
| 物理按键/触摸交互 | 治具无按键执行机构；本板无触摸屏且 LVGL 无 indev |
| I2C 扫描 / Unit / HAT / Module 外设 | 无外设接入且 StopWatch 无引脚文档，拒绝猜引脚 |
| ADC / PWM / Pin 读写 | 同上（未文档化引脚有与内部外设冲突风险） |
| camera / image / jpg / dl / code_scanner | 文档注明仅 CoreS3，本板确实不可导入 |
| 真实联网（HTTP/MQTT/BLE/ESP-NOW 往返） | STA 未连接、无凭据、无对端 |
| `Power.setExtOutput/setUsbOutput/setBatteryCharge/...` | 本槽位经 Grove/5V 供电，切换有断电风险，需显式授权 |
| 长时间动画/稳定性与内存压力 | 单次有界执行，未做长时间 soak |
| LVGL 文件图片加载是否可用 | 复现为 0x0，未定位是路径/驱动/尺寸刷新问题 |

风险与回滚：本轮仅执行只读查询、内存态脚本与一次复位；未写入固件、未改 NVS、未改服务配置。
唯一设备状态变更为一次 DUT reset（复位前设备已被脚本挂死）。RTC 被设置为 2026-09-22 10:30 附近，
如需恢复准确时间可通过 NTP 或再次 `rtc.init()`。

## 9. 复现方式

1. 读取 `code/upl2.py`，修改目标节点为实际测试槽位（内部信息，勿公开）。
2. `python3 code/upl2.py code/a1.py A1` 等依次执行；脚本自带 `*_START / *_RESULT / *_DONE` 标记。
3. 每个脚本均可在 `repl_exec` 下直接运行；大于约 400 字符的脚本必须走分片上传路径。
