# 原生虚拟设备验证

## 版本与复现

原环境使用 esp32sim `3266dad3a5a506ff530ff2752d913a9bff5560ca`。新运行时由 `b41360ac13ca669acdfa0538fd67b892cb5d1290` 加两个独立提交生成。[BMI270](https://github.com/m5agent/esp32sim/commit/25bcbebbbd6dd8162996a3587fa771e902f98ab6) 和 [classic ESP32](https://github.com/m5agent/esp32sim/commit/34bbe61f3d6f1f06a0e7b1b77314521205d61a97) 均在同一 release 构建验证。使用 [平台 b5d79c7f](https://github.com/m5agent/m5stack-esp-emulator/tree/b5d79c7f698916704e31e2d4d6735fec9430ec20) 的服务补丁和 ROM 清单，Rust 1.100.1，macOS arm64。

在独立 esp32sim 源码副本切到上述新提交。下列 PLATFORM 指向平台副本，ROM_DIR 提供经清单校验的 ROM。平台脚本使用相同的补丁和编译配置。

```sh
git apply --index "$PLATFORM/scripts/esp32sim-service-control.patch"
cargo build --locked --release -p esp32sim --bin esp32sim --bin esp32sim-p4
```

通过独立 Device Service 的 `/api/v1` 将虚拟 Flash 交给 `POST /artifacts`、`POST /firmware/import`，创建对应设备的 `runtime=esp32sim` 会话，未挂接 Unit。原生串口、帧、计时器、QOM 与输入取自同一会话。检查 evidence ZIP 的 CRC 后用 `purge=0` 停止。已归档每次运行的版本、Flash、二进制、ROM、串口摘要、帧和 ZIP 哈希，剔除串口中的私有信息及运行环境标识。首次读取旧平台串口时工具误用了新平台的字段名，已改为兼容两种响应并独立重跑，表内使用完整复测数据。

## #497 · Kamerton 0.5.3

`m5stack-sticks3`，ESP32-S3，8 MiB Flash 和 8 MiB PSRAM。issue 中的 8 MiB 快照为 `e3289d3f…`。另从 [原始版本](https://github.com/chemobook/Kamerton/tree/68a4043ccb3a04c28ef95d110c9ba377a58caeda) 对应的 2,367,328 字节合并 BIN 在偏移 0 放置、末尾补 0xFF，得到 `ecd7338f…`。两者仅在 0x9000 和 0xd000 所在的两个 4 KiB 块不同。

1. 旧版会初始化 BMI270，但 FIFO 没有转换数据。单独增加 FIFO 后，调试运行在 10 ms 周期间看到了 96 字节，固件仍报警。[Watch](https://github.com/chemobook/Kamerton/blob/68a4043ccb3a04c28ef95d110c9ba377a58caeda/main/sigcheck.h) 会将任一轴连续两秒完全恒定也视为传感器失效。
2. 模型使用客体时钟、量程、ODR 和下采样，维护 2 KiB 无头加速度 FIFO。部分读取保留完整帧，读空返回 0x8000，满时遵循流模式、停止模式及正在读取的帧保护。正常滤波模式按 [Bosch BMI270 数据手册 §4.7、表 8](https://www.bosch-sensortec.com/media/boschsensortec/downloads/datasheets/bst-bmi270-ds000.PDF) 加入可重复的转换噪声。±8 g 的 RMS 表在其他量程作为近似。没有更改固件、判定阈值或显示文本。
3. 两个最终会话都只初始化一次，运行超过 67 秒无复位和数据告警。另开 motion 会话，在第 3、6 秒附近分别轻按 A、B。静止读数 0.08 mm/s。第 15 秒注入 [0.25, 0, 0.85] g。第 16、17、18 秒各用 8 个 `kind=imu` 输入，X 从 −0.5 到 +0.5 g 交替，Y=0、Z=1 g，陀螺仪为零，主机请求间隔约 40 ms。显示 0.60 mm/s。第 32 秒注入 [−0.75, 0, 0.85] g，末次 QOM 一致。帧文件名与输入键名中的数字是采集目标时间，实际采集受轮询间隔影响。屏幕数值用于验证输入响应，不能当作真实仪器精度。

范围限于无头加速度模式。未验证带头或混合陀螺仪帧、真实振动频谱、校准和电气特性。

## #496 · FakeOBD 1.0.0

`m5stack-atom-lite`，ESP32 ECO3，4 MiB Flash，无 PSRAM，原合并 BIN 以 0xFF 补至 4 MiB，ROM 启动。没有 ELF，也没有启用 `--ble`。旧服务运行约 64.7 秒，Wi-Fi 行后无进展，LED 更新计数为 0。最早的唤醒实验虽然能打出启动行，随后仍异常退出。另一次实验遇到扫描与广播重叠时广播中断。均判定失败。

最终模型补上低功耗时钟和唤醒中断、交换表、广播描述符、扫描期满和软件中断。固件打印 BLE、Bluetooth、Free heap 和 Commands，约 68.94 秒客体时间内 LED 更新 111 次，无复位。另以相同二进制和 Flash 的独立副本执行回归。

```sh
target/release/esp32sim --chip esp32 --board m5stack-atom-lite \
  --flash-image "$FLASH_COPY" --boot rom --rom "$ROM_DIR/esp32_rev300_rom.elf" \
  --no-dump --debug ble --max-seconds 65
```

65 秒无输入对照读取了 1,378 个服务 FFF0 的 ADV_IND 描述符、200 个扫描窗口和 104 帧 RGB。另用全新副本将时限改为 10 秒并加 `--script evidence/uart.script`。UART0 依次输入 `s f s n s f s`，得到四次状态回复，P0133 先清除后恢复。诊断仅在宿主输出一次范围提示。广播和扫描来自客体同一控制器数据面。未建模无线对端、配对及 GATT/SPP 传输。TCP、真实射频、浏览器中的两个原应用及物理设备均为 NOT RUN。

## 回归与回退

单独对 classic ESP32 改动在同一主机上交替运行原版、修复版各三次。S3、C3、C6、classic 四组 30 秒 Hello 的指令计数和串口逐字节相同，未触发控制器提示。CPU 时间只作同机对照。BMI270 12 项和 RWBT 5 项针对性测试、原生与 wasm32 Clippy、证据隐私检查均通过。首轮 Clippy 的切片写法提示已更正并复测。回退时恢复原生运行时锁的旧提交与对应标签并重新构建。浏览器锁、ROM、固件、服务补丁均未改变。

## 独立的失败对照

同一构建还复测了[另外两款原始固件](https://github.com/m5agent/agent-work-logs/tree/fa3e35352dbd9d904923a4322ed0c1431a1b159d/records/m5stack-esp-emulator/2026-12-26-i2c-nack)。[复测摘要](evidence/idf-recheck-summary.json) 的 Tab5 在 66.39 秒内没有 JPEG 超时，出现 9 次 Store access fault 和 9 次复位。CoreS3 在 66.54 秒内误检 FACES 12 次，复位 12 次。两款应用的运行稳定性仍为 **FAIL**，未计入 #496 和 #497 的通过范围。

平台构建检查使用 Python 3.12，单元测试发现 2,734 项，跳过 9 项，无失败。四项清单校验、启动计时准备测试和范围检查通过。Node 合约首次未找到 Playwright，按原锁文件恢复依赖后重跑通过。以上静态和平台检查未用来代替固件测量。
