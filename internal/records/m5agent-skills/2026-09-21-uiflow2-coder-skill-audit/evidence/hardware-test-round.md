# StickS3 真机测试轮（summary，标识/端点已脱敏）

- 时间：2026-09-21（Asia/Shanghai）
- 前提：工程师重建并刷入带 UART REPL 的 UIFlow2 V2.5.3（板级改动 `MICROPY_HW_ENABLE_UART_REPL (1)`），
  设备中心 `repl_exec` 首次可用。
- 方法：`read_flash` 读应用描述符确认固件 → `reset_target` 恢复应用 → 分块写 `/flash/*.py`（700 B base64）
  → 设备端 sha256 校验 → `import` 后调用有界函数 → 记录 stdout/`exec_ok`。
- 脱敏：内网端点、节点标识、内部 SSID 均已移除；保留命令 ID 以便内部追溯。

## 探针

```
UIFLOW_REPL_PROBE_OK micropython 3.4.0; MicroPython 78ff170de9-dirty on 2026-09-21
```
固件：`V2.5.3 / micropython / 09:30:14 / Sep 21 2026 / v5.5.4-dirty`；板卡 ID `0x1a (26) = StickS3`。

## 结果汇总（21 项）

| 项目 | 结果 | 关键实测 |
| --- | --- | --- |
| M5.Lcd 绘制/字体/画布/亮度/旋转 | PASS | 135×240；文本宽度 118；CJK 字体 `AlibabaPuHuiTiCN24` 可绘制（宽度 92）；canvas 16bpp；亮度可读回 |
| Widgets 控件与方法 | PASS | Title/Label/Rectangle/Circle/Line/Triangle/QRCode 全部可创建与更新；COLOR/FONTS 正常 |
| Imu | PASS | `getType()=6`（BMI270）；静止 `abs(a)≈1.00` → 单位是 **g** |
| Power | PASS | 电量 89%、VBAT≈4014 mV、IBUS=0、VBUS≈4986 mV、LED 可控 |
| Speaker（M5 栈） | PASS（含缺陷） | 生成的 300 ms WAV 播放成功；`setVolumePercentage(5..100)` 全部变成音量 255 |
| Mic（M5 栈） | PASS | 1.1 s 采集 16000 B，非零样本 15637 |
| audio.Player/Recorder（ADF） | FAIL | 3 次复现挂死（`repl_timeout`），随后设备重启，录音文件未生成 |
| IR tx / rx | PASS(TX) / 未验证(RX) | `tx()` 无异常；无遥控器可验证接收 |
| WLAN/HTTP/socket | PARTIAL | 射频可扫描到 28 个 AP；未连接任何 AP，HTTP/socket 超时 |
| 文件系统 | PASS | `/flash` 读写/删除正常；statvfs block=4096 |
| I2C 扫描 | PASS（含文档不一致） | 内部 48/47 → 0x18/0x68/0x6e；Grove 10/9 → 空；文档建议的 1/2 扫不到；板级 54/53 报 `invalid pin` |
| UI 栈能力 | PASS | `m5ui`/`lvgl`/`lv` 均 ImportError；`lv_utils` ImportError(lvgl) |
| 按键 | PASS(API) | 回调注册与轮询可用；无物理按压 |
| time/RTC | PASS | ticks 精确；RTC 未校时（1970） |
| Pin/ADC | PASS | Pin 输出翻转；ADC 读数 3020–3668 |
| 图像解码 | PASS | jpg/png/bmp/pbm 均成功（≈18 ms/张） |
| usb.device | PASS(表面) | 模块可导入；未激活 HID |
| WDT | PASS | 喂狗 5 s 不重启；不喂狗约 3 s 后重启 |
| 分块传输+校验 | PASS | 17 个脚本全部 sha256 匹配 |
| Widgets.Image / Led / Display 别名 | PASS | jpg 加载成功；Led 亮度可设；`M5.Display is M5.Lcd` |
| `Mic.recordWavFile(path, rate, time)` | PASS | 16 kHz 1 秒 → 32044 B 合法 WAV；**该 API 在文档中 0 命中** |

## 真机确认的缺陷

1. `Speaker.setVolumePercentage(p)`：`p>1.0` 被钳位到 1.0 → 文档写 0–100，实际按 0.0–1.0 解释；
   `setVolumePercentage(50)` 会把音量顶到 255。`getVolumePercentage()` 用 `volume/255` 整除 → 除 255 外恒为 0.0。
2. `audio.Player`/`audio.Recorder`（ADF）在 StickS3 上挂死；同板 M5 音频栈正常。
3. `M5.Lcd.drawString(..., font=<非字体对象>)` 未做类型检查 → 非法指针解引用 → 整机重启（复现 2 次）。
4. IMU 示例标注 m/s²，实测单位是 g。
5. StickS3 的 I2C 引脚与 `docs/hardware/i2c.md` 的 S3 示例不一致。
6. `/flash/res/audio` 仅有 README.md，示例引用的 wav 资源不存在。
7. `Power.getType()` 返回布尔（PMIC 类型信息丢失）。

## 未验证

按键物理按压、IR 接收、网络请求、Unit/HAT/Chain 外设、USB HID 实际枚举。
