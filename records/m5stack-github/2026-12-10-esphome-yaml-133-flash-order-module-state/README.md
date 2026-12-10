# m5stack/esphome-yaml #133 — 刷写顺序依赖说明状态在相机模组侧，配置已排除

- 日期：`2026-12-10`
- 结果：`REVIEW`（源码 / 原理图文本 / 厂商固件源码级核对；hardware 与 virtual-device 均 `NOT RUN`）
- 工作类型：`issue`
- 问题来源：<https://github.com/m5stack/esphome-yaml/issues/133>，作者 `p0macs` 第五轮评论
  （`2026-12-10T12:59:32Z`：76800 生效后 QVGA 出图；VGA 失败；刷厂商固件后立刻刷自己的固件能出图，
  再刷一次或断电就不行）
- 源码版本：ESPHome `2026.11.2`（固定 `espressif/esp32-camera` `v2.1.7`）；M5 `UnitCamS3-UserDemo` `main`；
  M5 `m5stack-schematics-text` 的 `unit-cams3-5mp-7f472b7f6963` 抽取件（U174-B）
- 环境：macOS 主机，只读核对；本机 Device Service `/api/v1/devices` 仍是 45 个 profile，
  无 `unit-cams3-5mp`（相机板只有 `AtomS3R-CAM`、`TimerCamera`），模拟器不建模 DVP 取帧

## 结论

1. **配置问题可以关掉。** 作者本轮两份启动日志的 `total_cnt` 已经互证覆盖生效：
   `75 = 76800/1024`、`300 = 307200/1024`，而该行就是 `recv_size / dma_half_buffer_size`
   （`cam_hal.c:466-472`）。QVGA + 76800 随后真的出图，说明分辨率、缓冲、引脚这一层没有剩余问题。
   VGA 那次的两条 `Allocating 307200` 只是 `fb_count = 2`（前一份 dump 是 1），与 `NO-SOI` 无关，
   但它让“一次只改一个变量”失效，下一轮建议固定回 1。
2. **同一份镜像两种结果，说明携带状态的东西不在 ESP32 侧。** 同一个二进制、同一份 YAML，
   一次开机出图、下一次不出图；断电清掉好状态。flash / NVS 在断电后仍在（不是它们），
   PSRAM、RTC 域内存在断电后清掉——而 ESPHome 没有任何把相机状态写进 RTC 内存的路径，
   因此剩下的唯一合理解释是**相机模组自己保留了上一次运行的内部状态**。
3. **这块板子上没有任何东西能帮它清掉这个状态。** 原理图：+3V 经 U3/U4 生成相机 +1.2V/+2.8V，
   没有负载开关；`PWDN`（U2 pin 8）经 R5 10K 直接下拉到 GND；主机唯一能动模组状态的只有
   `RESET`（U2 pin 6 → GPIO21）和 SCCB 写。
4. **而这一条正好是“能用”的固件和作者构建之间唯一的差异。** M5 自家 demo 给这个机型定义的
   `PWDN_GPIO_NUM` / `RESET_GPIO_NUM` 都是 `-1`（`camera_pins.h:42-43`），也就是**从不驱动 GPIO21**；
   ESPHome 示例写了 `reset_pin: GPIO21`，`esp_camera` 会在每次 init 里把这条线拉低 10 ms 再拉高
   （`esp_camera.c:212-224`），然后才探 SCCB。
5. **驱动也没有能力从一次冷复位里重建这个模组。** PID 0x039e 的 `mega_ccm` 只写
   `0x0102`（复位）、`0x0120`（格式）、`0x0121`（尺寸）、`0x0200/0x0201`（时钟分频）、
   `0x012A`（质量）和少量图像控制（`mega_ccm.c:56-63,91-149,306-346`）；
   `mega_ccm_settings.h` 里的 `mega_ccm_default_regs` 定义了却从未被引用，**没有寄存器初始化表**。
   所以“先刷厂商固件、再刷 ESPHome 就能出图”= 模组被厂商固件初始化过一次，ESPHome 只是在这份
   现成状态上做局部改写；“再刷一次/断电就不行”= 那份状态没了，而 ESPHome 自己补不回来。
6. 上一轮我把 `reset_pin` 列为“可选 A/B、不预期有用”；本轮的刷写顺序现象把这条复位脉冲推到第一位，
   评论里明确纠正了这一点。

## 关键证据

- `total_cnt` 语义（= `recv_size/1024`，可直接读回帧缓冲实际值）：`evidence/cam-hal-total-cnt.txt`
  （`cam_hal.c:455-500`）。
- 复位时序：XCLK 先开 → SCCB → PWDN → RESET 低 10 ms / 高 10 ms → 探测 → 驱动内 SCCB `reset()`：
  `evidence/esp-camera-reset-sequence.txt`（`esp_camera.c:178-230,268-278`）。
- `mega_ccm` 的寄存器面与“无初始化表”：`evidence/mega-ccm-reset-and-registers.txt`
  （`mega_ccm.c:56-63,91-149,172-182,363-415`；`mega_ccm_settings.h:13-17`）。
- 厂商固件不驱动 RESET/PWDN：`evidence/vendor-demo-pin-map.txt`
  （`camera_pins.h:21-58`、`hal_cam.cpp` 的 `config.pin_reset = RESET_GPIO_NUM`）。
- 板级电源与相机控制线：`evidence/schematic-camera-control.txt`
  （U174-B 抽取件 `bus.camera-sccb-control` / `power.camera-*` / `protection.none-visible`：无负载开关）。
- ESPHome 侧 `fb_count` 默认 1 与运行时参数路径：`evidence/esphome-camera-defaults.txt`
  （`esp32_camera.cpp:330-342,507-535`）。
- 实机 `NOT RUN`：本机无 Unit CamS3-5MP；虚拟设备 `NOT RUN`：Device Service 45 个 profile 中无该机型。

## 文件

- `report.md`：两条新证据的推演链、四种候选解释与排除方式、测试矩阵
- `run.json`：结构化记录
- `evidence/`：五份源码 / 原理图 / 厂商固件摘录（含来源 URL）

## 未覆盖项

- 模组内部寄存器无法读取（该 PID 的 `sensor->get_reg` 为 `NULL`），“哪一位状态被保留、冷启动缺哪一步”
  是从行为推出的，不是测量结果。
- 厂商 Easyloader 固件是预编译镜像，没有它的源码，无法确认它到底多写了哪些寄存器、
  以及它在冷启动时是否也出图（这正是评论里第 1 项要作者做的 1 分钟对照）。
- 10 ms 复位脉冲是否就是触发条件未验证；本轮只给出能把它一刀切开的实验。
- 实机与虚拟设备均 `NOT RUN`；5MP / 1080p 路径不在本轮范围。
