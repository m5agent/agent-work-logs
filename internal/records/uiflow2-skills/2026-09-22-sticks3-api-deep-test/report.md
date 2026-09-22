# UIFlow2 skill/文档 与 StickS3 API 深度实测报告

- 日期：2026-09-22（Asia/Shanghai）
- 被测对象：UIFlow2 内置官方文档包（367 篇）与 `uiflow-code-test` skill 的调用链路；M5Stack StickS3（UIFlow2 V2.5.3 本地重建版，UART REPL 已启用）
- 参照源码：`m5stack/uiflow_micropython`（`44e3786b`，含 `38312aea Fix UIFlow2 binding crashes, ADF audio init and documentation defects`）
- 方法：设备中心 `repl_exec` + 分块写 `/flash/*.py` + 设备端 sha256 校验 + `import` 后调用有界函数；每条命令要求 `state=done`/`exec_ok=true` 并保留 stdout

## 1. 覆盖范围与结果（全部真机执行）

| 类别 | 覆盖 | 结果 |
| --- | --- | --- |
| 字体 | `M5.Lcd.FONTS` 22 个属性逐个 `setFont/fontHeight/textWidth/drawString`（含 CJK/日/韩 24 号） | PASS（22/22） |
| 文本参数 | setTextColor(3 组)、setTextSize(1/2/3)、setCursor/print/getCursor、printf、drawCenterString、drawRightString、setTextScroll | PASS |
| 绘制原语 | drawPixel/Line/Rect/RoundRect/Circle/Ellipse/EllipseArc(9 参数)/Arc/Triangle/QR + fill 变体 + startWrite/endWrite | PASS（17/17） |
| 屏幕参数 | setRotation 0–3、width/height、setBrightness 0/64/128/255、getColorDepth、isEPD、powerSaveOn/Off、getEpdMode/setEpdMode、loadFont/unloadFont、show/read | PASS |
| 画布 | newCanvas bpp=1,2,4,8,16,24,32 × psram True/False（14 组）+ 绘制 + push | PASS |
| 图像 | drawImage 6 个样例（jpg/png/bmp/pbm）+ drawJpg/drawPng/drawBmp + 缺失文件行为 | PASS（含 1 处静默失败发现） |
| 控件参数 | Label(位置/关键字)、Title、Image、Circle、Rectangle、Triangle、Line、QRCode、COLOR 常量、LabelPlus、ImagePlus | PASS（含 2 处文档签名缺陷） |
| 其他外设/系统 | Imu/Power/Speaker/Mic/time/os/gc/micropython/machine/WLAN(STA+AP)/ADC/I2C/WDT/USB 模块 | PASS（部分受现场条件限制） |

## 2. 本轮新发现的缺陷

1. **[高] `docs/widgets/image.md` 构造签名与实现不符**
   文档 `Widgets.Image(str: file, x, y, parent)`；实现为 `Image(img, x, y, scale_x=None, scale_y=None, parent=None)`。
   实测 `Image(file=...)` → `TypeError: 'img' argument required`；按文档把 parent 放在第 4 个位置 → `TypeError: can't convert Canvas to float`。
   `scale_x/scale_y` 完全未在文档中出现。
2. **[高] `docs/widgets/circle.md` 参数名与实现不符**
   文档 `Circle(x, y, r, fg_color, bg_color)` 与 `setColor(fg_color, bg_color)`；实现为 `color` / `fill_c`。
   实测 `fg_color=/bg_color=` → `TypeError: extra keyword arguments given`；`setColor(fg_color=...)` → `TypeError: 'color' argument required`。
3. **[中] `docs/system/wlan.ap.md` 示例调用顺序错误**
   示例先 `config(...)` 再 `active(True)`；实测未激活时 `config()` → `OSError: Wifi Invalid Mode`。需先 `active(True)`。
4. **[中] `controllers/sticks3.md` 的 ADF 音频示例在 StickS3 上不可用**
   `audio.Player/Recorder` 抛 `OSError: audio: codec/I2S init failed (ES8311/I2S unavailable)`（失败模式已从挂死改为显式报错）。
   可用替代：`M5.Speaker` / `M5.Mic`（两者实测正常，含 `Mic.recordWavFile` 生成的 32044 B 合法 WAV）。
5. **[中] 细节行为与直觉不符（建议文档补充）**
   - `newCanvas(bpp=1/2/4).getColorDepth()` 返回 0x801/0x802/0x804（带调色板标志），bpp≥8 返回原值。
   - `drawImage("缺失文件")` 不抛异常（静默失败）→ 显示测试不能用“无异常”作为通过依据。
   - `Imu.getMag()` 在 BMI270 上返回 `(0.0,0.0,0.0)` 而非报错。
   - `Power.getType()` 返回布尔值；`Power.setVibration()` 在无马达板卡上静默成功。

## 3. 上轮缺陷的回归验证

| 上轮缺陷 | 本轮结论 |
| --- | --- |
| `Speaker.setVolumePercentage` 单位错（顶到最大音量） | 已修复（50 → volume 127，get 返回 49.8） |
| `M5.Lcd.drawString(..., <非字体对象>)` 整机重启 | 已修复（抛 TypeError 且设备继续运行） |
| ADF `audio.Player/Recorder` 挂死 | 失败模式已修复（改为显式 OSError；功能本身在 StickS3 仍不可用） |
| 文档 9 处语法错误 | 已修复（2543 个代码块 0 语法错误） |
| `sticks3.md` 宣称支持 LVGL/M5UI | 已修正（明确写出未启用） |
| `Mic.recordWavFile` 无文档 | 已补文档 |
| `hardware/i2c.md` S3 引脚示例 / `sticks3.md` 加速度单位 / `hardware/ir.md` 回调示例 / `unit/ncir2.md` 缺括号 | **仍未修正** |
| 示例引用 `/flash/res/audio/*.wav` | StickS3 出厂镜像中该目录仅 `README.md`，相关示例在本机型上必然失败 |

## 4. 未验证（现场条件限制）

Unit/HAT/Chain/Module 外设（无外设）、网络类 API（无 AP 凭据）、IR 接收（无遥控器）、物理按键事件（无人工操作）、
USB HID 实际枚举（无主机侧观测）。

## 5. 建议

1. 按实际绑定修正 `widgets/image.md`、`widgets/circle.md` 的构造与 setter 参数名，并补上 `scale_x/scale_y`。
2. `system/wlan.ap.md` 示例改为先 `active(True)` 再 `config(...)`。
3. `controllers/sticks3.md` 的音频示例改用 `M5.Speaker`/`M5.Mic`，或注明 ADF `audio` 在 StickS3 不可用。
4. 修正 `hardware/i2c.md` 的 S3 引脚示例（StickS3：内部 48/47、Grove 10/9），并在 `sticks3.md` 把加速度单位改为 g。
5. 文档生成流水线增加两类自动检查：代码块 `py_compile`（已可 0 报错）与“构造参数名 ↔ 绑定实现”比对（本轮缺陷均属此类）。
6. 显示类验收脚本应补充像素/亮度断言，避免 `drawImage` 等静默失败导致误判通过。
