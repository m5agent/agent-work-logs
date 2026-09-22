# 原始观测摘要（已脱敏）

- 采集时间：2026-09-22（Asia/Shanghai），UTC+08:00
- 采集方式：Device Test Center `repl_exec`（taskless 命令），stdout 逐条摘录
- 脱敏说明：删除内网端点、被测节点 ID；保留固件/构建标识、返回结构与数值
- 原始数据：本次运行的命令历史与完整 stdout 保存在内部任务记录中（task ID 见 run.json）

## 环境自证

```
SYS_VERSION 3.4.0; MicroPython 78ff170de9-dirty on 2026-09-22
SYS_IMPL (name='micropython', version=(1, 27, 0, ''),
          _machine='M5STACK StopWatch with ESP32-S3R8', _mpy=11014,
          _build='M5STACK_StopWatch', _thread='GIL')
LVGL_VER 9 3 0
display_resolution = (468, 468)
display_rotation = 0
dpx(10) = 8
```

## M5.Lcd.FONTS 全量字体矩阵（setFont + drawString + textWidth + fontHeight("Ag8")）

```
ASCII7              26 15      AlibabaPuHuiTiCN24  46 26
DejaVu9             26 15      AlibabaSansJA24     46 27
DejaVu12            30 16      AlibabaSansKR24     46 25
DejaVu18            38 21      EFontCN24           46 26
DejaVu24            51 27      EFontJA24           46 27
DejaVu40            84 44      EFontKR24           46 25
DejaVu56            91 49      Montserrat12        26 15
DejaVu72           100 52      Montserrat14        30 16
                               Montserrat16        34 18
                               Montserrat18        38 21
                               Montserrat24        51 27
                               Montserrat40        84 44
                               Montserrat44        91 49
                               Montserrat48       100 52
```
CJK 渲染：AlibabaPuHuiTiCN24 中文测试 → textWidth 96；AlibabaSansJA24 日本語 → 72；
AlibabaSansKR24 한국어 → 69；EFontCN24 中文 → 48。
文档中“弃用字体 → 替代字体”映射在真机上全部成立
（ASCII7/DejaVu9≡Montserrat12、DejaVu12≡Montserrat14、DejaVu18≡Montserrat18、
DejaVu24≡Montserrat24、DejaVu40≡Montserrat40、DejaVu56≡Montserrat44、
DejaVu72≡Montserrat48、EFont*24≡Alibaba*24）。

## LVGL 字体（lv.font_*）与 lv.label 实测

```
font_montserrat_12 25x15   font_montserrat_40 83x44   AlibabaPuHuiTi_CN24 46x26
font_montserrat_14 29x16   font_montserrat_44 90x49   AlibabaSans_JP24    46x27
font_montserrat_16 33x18   font_montserrat_48 99x52   AlibabaSans_KR24    46x25
font_montserrat_18 37x21   font_montserrat_24 49x27
```

## 显示参数

```
rotation 0/1/2/3 -> getRotation 一致，width/height 恒为 468x468（圆屏）
setColorDepth 16 -> 16 ; 8 -> 8 ; 24 -> 24 ; 恢复 16 -> 16
setBrightness 可用（Display / Lcd / Widgets 三处入口），getBrightness 可用
setTextSize / setTextScroll / setCursor / getCursor 可用；不存在 setTextWrap
M5.Display.newCanvas(w,h,bpp,psram) bpp=2/8/16/24 均可创建并 push
  注意 bpp=2 时 canvas.getColorDepth() 返回 2050（含 0x800 标志位），8/16/24 原值返回
```

## 关键失败/缺陷复现输出

```
# M5Msgbox / M5Win（新固件仍缺方法）
D3_MISSING msgbox ['get_text','set_text','set_long_mode','set_shadow','unset_shadow','event']
D3_MISSING win    ['get_text','set_text','set_long_mode','set_shadow','unset_shadow','event']
D3_MISSING roller ['get_text','set_text','set_long_mode','set_shadow','unset_shadow','event']
（roller 文档仍保留 `event(callback, event, user_data=None)`）
msgbox_set_long_mode = FAIL AttributeError("'M5Msgbox' object has no attribute 'set_long_mode'")

# M5Button 空章节方法
btn_unset_shadow       = FAIL NotImplementedError()
btn_set_pressed_effect = FAIL NotImplementedError('Wave effect is not implemented yet.',)

# M5Scale ROUND_INNER
MODES 0 1 2 4 8 16                    # H_TOP H_BOTTOM V_LEFT V_RIGHT ROUND_INNER ROUND_OUTER
SCALE_FAIL ROUND_INNER KeyError(8,)
SCALE_OK   ROUND_OUTER

# M5Spinbox.value2raw 参数个数
V2R_FAIL (10,)      TypeError('function takes 3 positional arguments but 1 were given',)
V2R_FAIL (10, 3)    TypeError('function takes 3 positional arguments but 2 were given',)
V2R      (10, 3, 1) 1000            # 文档只写 value2raw(value)

# M5Chart.hide_series 参数个数
HIDE_FAIL (s,)      TypeError('function takes 3 positional arguments but 2 were given',)
HIDE      (s, True) None            # 文档只写 hide_series(series)

# RTC（新固件，决定性顺序测试）
rtc.init((2026,1,2,3,4,5,6,0)) -> local_datetime (2026,1,2,4,3,4,5,916)
rtc.init((2026,1,2,23,58,59,6,0)) -> local_datetime (2026,1,2,4,23,58,59,830)
结论：init 顺序 = (年,月,日,时,分,秒,星期,微秒)；星期由日期推算，输入值被忽略
      → controllers/stopwatch.md 示例的字段顺序正确，仅 339 的星期值越界（无效但不致错）

# Speaker 音量百分比（新固件）
初始 getVolume=128 getVolumePercentage=50.19608
setVolumePercentage(0.9) -> getVolume=229 getVolumePercentage=89.803928
setVolumePercentage(80)  -> getVolume=204 getVolumePercentage=80.0
setVolumePercentage(50)  -> getVolume=127 getVolumePercentage=49.80392
setVolume(128)           -> getVolumePercentage=50.19608
结论：setter 同时接受 0.0-1.0 与 0-100 两种写法（≤1 视为比例），getter 恒返回 0-100

# Power
pwr_type = True (type bool)          # 期望电源管理类型
pwr_ext_v = 5272.0 ; pwr_ext_i = 5272.0   # 电压与电流返回同一数值
pwr_vbus  = 0 ; getPortVbus/getPortCurrent -> None
pwr_batt_level=100 batt=4844mV batt_i=0 charging=False usb_out=False ext_out=True

# 音频资源
/flash/res/audio 目录内容 = ['README.md']      # 无任何 WAV
Speaker.playWavFile('/flash/res/audio/poweron_2_5s.wav') -> OSError(2) ENOENT
/flash/res/img 目录内容 = README.md, default.jpg, default.png, m5stack.pbm,
                          uiflow.bmp, uiflow.jpg, uiflow.png

# 图像
m5ui.M5Image('/flash/res/img/uiflow.png').get_width/height = 44/44
m5ui.M5Image('/flash/res/img/default.jpg')                 = 32/32
m5ui.M5Image('/flash/res/img/defalut.jpg')                 = 0/0（不抛异常，静默失败）
lv.image().set_src('/flash/res/img/uiflow.png')            = 0/0
lv.fs_get_letters(buffer) -> b'S'；fs_is_ready(0..3) -> False

# 无 LVGL 初始化直接使用 LVGL（危险行为）
未调用 m5ui.init() 时创建 lv.label / lv.screen_active 相关对象
  -> 命令 repl_timeout（阻塞 >60s，设备无异常输出，也不抛异常），
     需对 DUT 执行一次 reset 才能恢复（恢复后 ticks_ms 归零，启动横幅 UIFlow2 v2.5.3）

# LVGL 输入设备
indev_active() -> False    # 未注册任何 LVGL 输入设备（无触摸屏）

# 启动串口（reset 后）
E (2125) i2c.master: this port has not been initialized, please initialize it first
... UIFlow2 V2.5.3 / Startup with network type: WIFI

# 传输可靠性（P4 -> DUT raw REPL）
发送 s='A'*N; print(len(s))：
  N=100/200/300 -> 完整
  N=400 -> 390 / 329 / 369 / 510（间歇丢字节）
  N=500 -> 393 / 399 / 466（3/3 损坏）
  N=700 -> 597 ; N=1000 -> 779 ; N=2000 -> 1531 ; N=3000 -> 1703
base64 分片长度 250 传 4/4 成功、300 传 2/4 成功；
单次 payload 总长 410 字符以上几乎必坏（SyntaxError 行号随机 / base64 incorrect padding）

## 视觉证据（参考级）

- 文件：`m5ui-render-camera-reference.jpg`（原始文件，未裁剪）
- SHA256：`3ee59eb31823c7063ec17b655469db059e5a49d9b38936b14f6dd32f1e1d08a4`
- 采集时间：2026-09-22 11:30 (+08:00)
- 场景：`m5ui.M5Page(bg_c=0xFFFFFF)` + M5Label(font_montserrat_48) + M5Bar + M5Arc + M5Chart(折线)
- 判读：圆屏区域明显点亮为白底（与周边暗场形成对比），确认 m5ui/LVGL 渲染在该固件上正常输出；
  画质差（画面旋转、低照度），**仅作“有渲染输出”的参考，不能用于像素级 UI 校验**

## 其余细节 API（补充轮）

```
Widgets.Title(...)                -> <Label>            # 文档示例使用，可用
Widgets.FONTS                     -> 与 M5.Lcd.FONTS 相同的 22 个字体
M5.Lcd.loadFont / unloadFont      -> 均存在
M5.Lcd.powerSaveOn / powerSaveOff -> OK；getBrightness -> 127
m5ui.event_loop(1)                -> OK（1 个参数）
m5ui.deinit() / m5ui.init()       -> 可重复调用
Speaker.stop / getPlayingChannels / isEnabled / isRunning / end -> OK
Mic.config("sample_rate")         -> 8000
Imu.getMag()                      -> (0.0, 0.0, 0.0)      # 无磁力计
Power.setLed / setVibration(0) / getKeyState -> OK
hardware.RTC().timezone()         -> 'GMT0'
M5.Lcd.setEpdMode                 -> 无 lv.EPD_MODE 枚举（本板非 EPD，未适用）
```
