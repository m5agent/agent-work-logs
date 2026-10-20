# M5StopWatch-QEMU：修复官方 UIFlow2 启动到应用 UI

- 日期：`2026-10-20`
- 结果：`PASS`（启动到 UIFlow2 应用 UI）；`PARTIAL`（完整 UIFlow2 自动化链路未验收）
- 工作类型：`fix`
- 对象：`zqqf16/M5StopWatch-QEMU @ 32d86576e783988fef1a489cb362dfda92a7aeda`（v0.1.0）
- 运行内核：QEMU `9.2.2`，`build/qemu` base `da100c909249926b9f4458f18e4f2d216d08f51a`
- 固件：官方 `UIFlow2-StopWatch-v2.5.3` merged image
- 对照固件：官方 `C152-StopWatch-UserDemo-V0.5`

## 结论

官方 UIFlow2 v2.5.3 现在可以在 QEMU 中越过 ROM、二级 bootloader 和板级探测，进入 UIFlow2 启动器，并在 466×466 CO5300 屏幕上显示完整 UI。修复后同一 QEMU 仍可启动官方 UserDemo，未出现回归。

StopWatch 的 CO5300 framebuffer 是 466×466 方形内存，实际玻璃是圆形 AMOLED。QEMU 输出到 console 时已按内切圆裁剪四角，截图展示的是圆形可见区域；framebuffer 内存本身仍是方形。

这不是单点问题。主要阻塞依次为：

1. ESP32-S3 SENS/SAR ADC 未建模，UIFlow2 在 `SENS_MEAS1_DONE_SAR` 上永久等待。
2. 片上模拟 I2C（regi2c）和温度传感器 ready 状态未建模。
3. FE/PHY 内部窗口未建模，bootloader 在 PHY ready 和内部计数器的轮询上停住。
4. StopWatch 的 I2C0/I2C1 只有单控制器和单中断源，无法同时满足 UserDemo 与 UIFlow2。
5. M5GFX 的 StopWatch 自动探测使用 GPIO47/48 软件 I2C；QEMU 没有把 GPIO 波形桥接到 I2C 器件。
6. M5PM1 器件 ID 模型错误（`0x0150`，M5GFX 期望 `0x2050`）。
7. 软件 I2C 读最后一个数据位时释放 SDA 过早，M5PM1 ID 被读成 `0x2151`，导致 `_check_m5pm1()` 失败，板型无法确定，AMOLED 电源/复位序列不执行。

## 关键证据

- 官方 UIFlow2 启动器画面：`evidence/uiflow2-launcher-466x466.png`
- 官方 UserDemo 回归画面：`evidence/userdemo-guide-466x466.png`
- 官方 UIFlow2 串口尾部：`evidence/uiflow2-serial.log`
- 最小源码补丁：`patches/0001-qemu-uiflow2-stopwatch-boot.patch`
- 固件与产物 SHA256：`evidence/hashes.txt`
- 环境：`evidence/environment.txt`

## 目录

- `report.md`：根因、改动、复现、边界和回滚
- `run.json`：机器可读的执行与验收记录
- `patches/`：可直接应用到 `build/qemu` base 的补丁
- `evidence/`：截图、串口日志、哈希和环境

## 未覆盖项

- 未验证 UIFlow2 的 Wi-Fi/云端连接、M5Things 绑定和 Access Code 获取。
- 未验证 REPL 下发用户 Python、文件系统写入和自动断言。
- 未验证所有页面和触控控件的交互；启动器当前是状态页，画面上的 X/问号不是可点击控件。
- PHY/RF/ADC/温度传感器是 bring-up stub，不代表真实射频或校准精度。
