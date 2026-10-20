# M5Stack QEMU 首批 ESP32-S3 多机型 UIFlow2 适配

- 日期：`2026-10-20`
- 结果：`PASS`
- 工作类型：`code_change`
- 问题来源：用户要求把 StopWatch 之外的多台 ESP32 设备适配为可烧录、可显示、可输入测试的虚拟主机
- 源码版本：`M5StopWatch-QEMU` upstream `32d8657`；QEMU 工作树 base `da100c9`；模拟器项目 `96d6c0d`
- 环境：macOS arm64、QEMU `9.2.2`、M5Stack UIFlow2 v2.5.3、QMP、LittleFS

## 结论

首批四台设备已完成 QEMU 内验收，覆盖方形/圆形、SPI AMOLED、ST7735、ST7789、ILI9342 以及 GPIO 按键和电容触摸：

- StopWatch：466x466 圆屏，触摸注入；
- StickS3：135x240，A 键；
- AtomS3R：128x128，GPIO41；
- CoreS3：320x240，FT5x06 触摸。

四台均运行未修改的官方 UIFlow2 v2.5.3 应用镜像，仅替换用户 LittleFS 分区中的 `boot.py` / `main.py`。输入后截图哈希改变，屏幕计数 `0 -> 1`。

## 关键证据

- eFuse 根因：ESP32-S3 `PKG_VERSION` 位于 BLOCK1 bit 117；StickS3/AtomS3R 必须设为 `1`，CoreS3 保持 `0`。
- CoreS3 PSRAM：该 UIFlow2 构建使用四线 PSRAM，StopWatch/StickS3/AtomS3R 使用八线 PSRAM。
- SPI 面板：补齐 DC 命令/数据相位、CASET/RASET/RAMWR、RGB565、玻璃方向与触摸坐标。
- 输入结果：StickS3 `key:a`、AtomS3R `key:a`、CoreS3 `touch:160,183` 都通过通用 runner 的截图差异断言。
- 回归：StopWatch `tests/uiflow2/stopwatch_ui_test/run_test.py` 继续返回 `PASS`。

## 文件

- `report.md`：根因、实现与验证细节
- `run.json`：结构化记录
- `evidence/`：输入前后 PNG、串口日志

## 未覆盖项

- 本记录不是真机验证；真机/官方固件行为仍需在实体设备上复核，尤其是 CoreS3 PSRAM、触摸坐标和圆屏可见区域。
- AtomS3R/CoreS3 的部分外设（IMU、音频、摄像头、RTC、RGB LED）尚未做功能级断言。
- Cardputer-ADV、StamPLC、StackChan、PaperMono、PaperColor、NanoC6、Nesso N1、Tab5、Core2 仍在后续批次。
