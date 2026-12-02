# m5stack/esphome#6 Unit Roller485 复审报告

## 1. 背景与目标

上一轮评审（2026-12-01，head `511df0f`）提出三点非阻塞观察：0x33 只在每连接首次
LED 写入时写、V4 的 mode 5 未暴露、`MULTI_CONF` 默认地址 0x64 可能指向同一 Unit。
作者回复并提交 `f22d7f3b3`，同时提供了 CoreS3 实机数据、YAML、启动日志和固件版本。
本轮目标是复核新提交是否关闭第 1 点，并只回答新增问题。

## 2. 结论

- **0x33 修复正确**。`write_led_()` 现在每次都发送 `B, G, R, 1` 四个字节，0x33 不再
  依赖 `led_mode_set_` 缓存；`led_brightness_set_` 只负责 0x12。
- **0x12 亮度仍有一次/连接的残留**。Unit 菜单 `u8g2_disp_menu_7_1()` 会修改
  `brightness_index`（0x12）并保存到 Flash；组件只在连接时写 100，之后不再恢复。
  这不是阻塞项，但需要明确它是有意让 Unit 亮度作为全局上限，还是漏掉了同类问题。
- **mode 5 注释可接受**。V4 源码有 `MODE_POS_SPEED = 5`，I2C 写路径接受 `mode < 6`；
  V3 协议文档列 1~4。作者在 select 处加了注释，说明 mode 5 时 select 保持原状态，
  足以避免误解。
- **`MULTI_CONF` 说明可接受**。每台 Unit 需要先在自己菜单里改地址，再在 YAML 配
  `address:`；这与其它 I2C 组件一致。建议在组件文档补一句，不阻塞。
- 启动时 `Communication failed` 是首次 poll 与 AW9523 上电时序赛跑，下一轮已自行清除，
  属预期现象。

## 3. 验证环境与执行

- 代码：`m5stack/esphome @ f22d7f3b3c63a129f5f1082dc4306616d0f83b38`。
- 构建：ESPHome 2026.11.0-dev，`board: m5stack-cores3`，`framework: esp-idf`
  （ESP-IDF 5.5.6），`python -m esphome compile code/pr6-probe.yaml` 成功。
- 主机单测：`script/cpp_unit_test.py m5_unit_roller485` → 22/22 PASS。
- 虚拟设备：本机 Device Service 的 `cores3` QEMU profile，挂 `roller485` Unit 到
  PORT.A（SDA GPIO2 / SCL GPIO1，0x64），固件为上面的 factory.bin（16 MB padded）。
- 探针动作（一次性 script，避免 interval 周期互相干扰）：
  1. `write_byte(0x33, 0)` 模拟 Unit 菜单把 `rgb_show_mode` 关掉；
  2. `light.turn_on` 红色；
  3. 回读 0x33/0x12；
  4. `write_byte(0x12, 20)` 模拟菜单改亮度；
  5. `light.turn_on` 蓝色；
  6. 回读 0x33/0x12。

## 4. 观察结果

串口（已去 ANSI，完整见 `evidence/02-serial-console.txt`）：

```text
[I][probe:080]: MENU33 set=0 ok=1 read=0 rok=1
[I][probe:095]: AFTER-LIGHT mode=1 (mok=1) brightness=100 (bok=1)
[I][probe:102]: MENU12 set=20 ok=1 read=20 rok=1
[I][probe:117]: AFTER-LIGHT2 mode=1 (mok=1) brightness=20 (bok=1)
```

解读：

- 0x33 被置 0 后，一次颜色写入把它恢复为 1，证明第 1 点已关闭。
- 0x12 被置 20 后，颜色写入只改 0x30..0x33，0x12 保持 20。若 Unit 亮度被当成
  全局上限，HA 的亮度百分比会被再乘一次；若组件本意是保持 Unit 满亮度，则需要在
  `read_settings_()` 读 0x12 并在不等于 100 时重写，或每次颜色写入都带 0x12。
- 模型报告 `Firmware version: 3`，作者实机报告 1；V3 协议文档写死 3、V4 源码为 4。
  作者单位可能是更早的构建，不影响本轮结论。

## 5. 协议与源码对照

- `M5Unit-Roller485-Internal-FW@7216b24`：
  - `i2c_protocol.c`：`rx_data[0]` 在 `0x30..0x33` 时按 4 字节写，`rx_mark[3]` 置
    `rgb_show_mode = 1`；`0x10..0x12` 读回 `motor_id`、`bps_index`、
    `brightness_index`。
  - `u8g2_disp_fun.c::u8g2_disp_menu_7_1()`：`<RGB%>` 菜单调整 `brightness_index`
    （0~100），退出时 `flash_data_write_back()`；`main.c` 将 `brightness_index`
    存到 `flash_data[33]`。
  - `mysys.h`：`MODE_SPEED=1, MODE_POS=2, MODE_CURRENT=3, MODE_DIAL=4,
    MODE_POS_SPEED=5, MODE_MAX=6`。
- `M5Unit-Roller@90c84dd`：`ROLLER_MODE_SPEED..ROLLER_MODE_ENCODER` 仅 1~4；
  `I2C_ID_REG=0x10`、`I2C_RGB_BRIGHTNESS_REG=0x12`。
- V3 协议文档（`M5Stack-Unit-Roller485-I2C-Protocol.md` V2.2）：`0x10~0x12` 为
  RS485 配置（ID/波特率/RGB 亮度），`0xFE` 固定返回 3，模式 1~4。

## 6. 未覆盖项与风险

- 无实机：电机转速/位置/电流、真实堵转、编码器模式、LED 光学、RS485 帧与电气层
  均 `NOT RUN`。作者报告的 300→297 rpm、90°→89–92°、300 mA 仅作为作者证据引用。
- 虚拟模型不模拟电机物理，`actual-speed-rpm` 等反馈是固定 fixture；不能据此判断
  控制环性能。
- 0x12 残留只在寄存器层验证，未测实际 LED 亮度变化。
- 构建只验证了 esp32-idf；未重复 `test_build_components.py` 的组件矩阵。

## 7. 回滚/影响

无代码改动，仅评审与虚拟验证；不影响上游仓库。
