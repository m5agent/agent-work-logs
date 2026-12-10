# esphome-yaml #133 第五轮：刷写顺序依赖、模组状态保留与配置排除

## 1. 背景与现象

`m5stack/esphome-yaml#133`（Unit CamS3-5MP / U174-B，PY260 + PID `0x039e` "MEGA_CCM" /
ESPHome `2026.11.2` 固定 `esp32-camera v2.1.7`）前四轮的结论是：
`Got invalid frame from camera!` 的原因是首块 1 KB 内没有 `FF D8 FF`（`cam_hal: NO-SOI`），
`ll_cam_stop()` 丢帧、帧队列空、4 s 超时；当时 JPEG 帧缓冲覆盖（76800）还没有进入镜像。

作者本轮给出三件事：

1. 补上 `CONFIG_CAMERA_JPEG_MODE_FRAME_SIZE_CUSTOM=y` + `..._FRAME_SIZE=76800` 后
   `total_cnt: 75`、`Allocating 76800`，QVGA **不再报 invalid frame，能出图**。
2. 改 VGA 并把 `..._FRAME_SIZE` 改成 `307200` 后，`total_cnt: 300`、两条 `Allocating 307200`，
   但**仍然 invalid frame**。
3. 一个刷写顺序规律：

   | 操作序列 | 结果 |
   | --- | --- |
   | 冷启动 + ESPHome 固件 | 失败 |
   | 刷 Easyloader（厂商固件）→ 立刻刷 ESPHome 固件 | **成功**（QVGA、VGA 都成功过） |
   | 在上述成功状态下再刷一次 ESPHome 固件 | 失败 |
   | 在上述成功状态下断电重上电 | 失败 |

问题：为什么“先刷厂商固件再刷自己的固件”能出图，而再刷一次或断电就不行；下一步该怎么办。

## 2. 推演

### 2.1 配置与缓冲已排除（可由日志直接读回）

`cam_hal.c:455-472`：

```c
cam_obj->dma_node_cnt = (cam_obj->dma_buffer_size) / cam_obj->dma_node_buffer_size;
cam_obj->frame_copy_cnt = cam_obj->recv_size / cam_obj->dma_half_buffer_size;
ESP_LOGI(TAG, "buffer_size: %d, half_buffer_size: %d, node_buffer_size: %d, node_cnt: %d, total_cnt: %d", ...);
```

JPEG 且非 PSRAM-DMA 时 `dma_half_buffer_size = 1024`（`target/esp32s3/ll_cam.c`），
所以 `total_cnt` 就是“帧缓冲字节数 / 1024”，是一个能直接读回 `recv_size` 的探针：

- `75 × 1024 = 76800 = 320×240`，与 `Allocating 76800` 一致 → 覆盖生效；
- `300 × 1024 = 307200 = 640×480`，与两条 `Allocating 307200` 一致 → 覆盖也生效。

`Allocating` 出现两次是 `fb_count = 2`（`cam_hal.c:497-511` 按 `frame_cnt` 循环分配），
而 ESPHome 默认 `fb_count = 1`（`esp32_camera.cpp:338`），前一份 `dump_config` 也打印
`Framebuffer Count: 1`；这次 VGA 同时改了分辨率和缓冲数量，属于两个变量一起动。
`NO-SOI` 的判定在首块、与帧缓冲容量无关，所以它不解释失败，但说明下一轮要固定 `fb_count`。

结论：引脚、分辨率、JPEG 缓冲这一层没有剩余问题；QVGA + 76800 已经用作者自己的设备证明“这条路能出图”。

### 2.2 同一份镜像两种结果：状态不在 ESP32 侧

同一个二进制、同一份 YAML，一次出图一次不出图；断电清掉好状态。逐项排：

| 候选载体 | 跨 ESP32 复位 | 跨断电 | 是否可能 |
| --- | --- | --- | --- |
| flash 镜像 | 保留 | 保留 | 否（同一镜像两种结果） |
| NVS | 保留 | 保留 | 否（断电后仍应保留好状态） |
| PSRAM | 重新初始化 | 清空 | 否（每次复位都重来，无法解释差异） |
| RTC 域内存 | 保留 | 清空 | 否（ESPHome 没有把相机状态写入 RTC 内存的路径） |
| **相机模组内部状态** | **保留** | **清空** | **是** |

原理图（U174-B 抽取件）进一步说明这块板子**没有能力**在主机侧清掉它：

- `+5V → U1 SY8089 → +3V → U3 HX6306P122MR → +1.2V`（U2 DVDD pin 10）、
  `U4 XC6206P282MR → +2.8V`（U2 DOVDD pin 11 / AVDD pin 4），**没有负载开关**（`protection.none-visible`）；
- `U2 pin 8 PWDN`（图上标 PWDN）经 `R5 10KΩ` 直接下拉 GND，主机不可控；
- 主机能动模组状态的只有 `U2 pin 6 RESET → GPIO21` 和 SCCB（`SIO_C → GPIO41`、`SIO_D → GPIO17`）。

所以“好状态”只能是模组自己保留的上一份配置；断电把它清掉，与作者观察完全一致。

### 2.3 唯一的 host 侧差异：GPIO21 复位脉冲

- M5 自家 demo 给这个机型（`CAMERA_MODEL_ESP_EYE` 分支）定义
  `#define PWDN_GPIO_NUM -1`、`#define RESET_GPIO_NUM -1`（`camera_pins.h:42-43`），
  `hal_cam.cpp` 原样传给 `esp_camera_init`，因此**厂商固件从不驱动 GPIO21**，
  模组只靠上电状态 + 驱动内 SCCB `reset()`（`0x0102` 写 `0x00`/`0x01`，`mega_ccm.c:56-63`）。
- ESPHome 官方示例写的是 `reset_pin: GPIO21`，`esp_camera` 在 `camera_probe()` 里
  XCLK 开（`:181-182`）→ SCCB（`:188`）→ 把 RESET 拉低 10 ms、拉高 10 ms（`:212-224`）
  → 探测 → 驱动内 SCCB `reset()`（`:273-276`）。

也就是：**能用出图的固件不碰这条线，出不了图的构建每次 init 都复位它。**

### 2.4 驱动无法从冷复位重建模组

`mega_ccm`（PID `0x039e`）对该模组写的寄存器只有：

| 寄存器 | 用途 | 位置 |
| --- | --- | --- |
| `0x0102` | 复位（0x00 → 0x01，随后 1 s 延时） | `mega_ccm.c:56-63` |
| `0x0120` | 像素格式（JPEG=1） | `:65-89` |
| `0x0121` | 分辨率 | `:91-149` |
| `0x0200` / `0x0201` | SYSTEM_CLK_DIV / SYSTEM_PLL_DIV（只对 QVGA/VGA/HD/UXGA/FHD 写） | `:102-127` |
| `0x012A` | JPEG 质量 | `:172-181` |
| `0x0122-0x0124,0x0126,0x0127,0x012B,0x012C,0x0130,0x0131,0x0133,0x0134` | 亮度/对比度/饱和度/AWB/特效/翻转/镜像/AGC/曝光 | `:151-303`、`esp32_camera.cpp:517-547` |

`mega_ccm_settings.h` 里定义了 `mega_ccm_default_regs`（只有 0x0120=1、0x0121=1 两条），
但 `mega_ccm.c` 只 `#include` 了头文件、从未引用该表（`grep default_regs mega_ccm.c` 只命中 include 行）。
**这个驱动没有初始化表**，它对模组的控制是“局部改写”，不是“重建”。

推论：厂商固件（很可能带更完整的初始化序列）把模组配置到可用状态后，ESPHome 只在这份状态上改
格式/尺寸/质量就能出图；一旦好状态被断电清掉、或被某次 init 弄坏，ESPHome 自己补不回来，
于是“再刷一次 / 断电”都失败。这条与全部四种观测一致，也解释了为什么 VGA 曾经成功过
（当时它继承的仍然是厂商固件留下的状态）。

### 2.5 自我纠正

第四轮把 `reset_pin` 列为“可选 A/B、不预期有用”。本轮原理图确认 GPIO21 就是模组 RESET、
且厂商固件明确不驱动它，再加上刷写顺序现象，这条应当升到第一位——评论里写明了这次纠正。

## 3. 测试矩阵（交给作者，按顺序）

| # | 操作 | 判定 |
| --- | --- | --- |
| 1 | 刷着 Easyloader 固件直接断电重上电（不刷任何东西） | 仍出图 → 模组上电状态本身可用，差异在 host 侧（复位脉冲）；不出图 → 模组上电状态本来就不可用，ESPHome 只是没重建它 |
| 2 | 从 YAML 删掉 `reset_pin: GPIO21`，冷启动 | 出图 → 10 ms GPIO21 脉冲是把模组带进坏状态的动作，修法在 `esp_camera`（更长复位保持/不复位），YAML 改不了脉宽；仍失败 → 复位脉冲不是触发条件 |
| 3 | 在失败状态下只做软件重启（HA Restart / `esphome` restart，不断电、不刷写） | 出图 → 失败状态来自上电路径，刷写顺序无关；仍失败 → ESPHome 自己的 init 产出这个状态，“先刷厂商固件”纯粹是继承 |
| 4 | 在能出图的序列里改一个可见项（如 `vertical_flip: true`）看画面是否翻转 | 不翻 → 你看到的是厂商固件留下的配置，坐实“没有初始化表”；翻 → 你的配置确实下发到了模组，问题只在冷启动路径 |

辅助：这一轮请把 `framebuffer_count` 固定回 1（默认值），避免又一次两个变量一起动。

## 4. 变更范围与影响面

本轮不改任何仓库、不 push、不改他人仓库，只在 issue 下回复一条英文评论；issue 保持 OPEN。

## 5. 环境与命令

- 只读源码核对：`gh issue view 133 --repo m5stack/esphome-yaml`；
  `curl` 拉 `espressif/esp32-camera v2.1.7`（`driver/esp_camera.c`、`driver/cam_hal.c`、
  `sensors/mega_ccm.c`、`sensors/private_include/mega_ccm_{regs,settings}.h`）与
  `esphome/esphome`（`esp32_camera.cpp`）、`m5stack/UnitCamS3-UserDemo`
  （`firmware/src/hal/cam/{hal_cam.cpp,camera_pins.h}`、`firmware/platformio.ini`）。
- 原理图：本机 `~/Documents/m5stack-schematics-text/artifacts/facts/unit-cams3-5mp-7f472b7f6963.json`。
- 设备清单：本机 Device Service `GET /api/v1/devices` → 45 个 profile，无 `unit-cams3-5mp`。
- 未构建、未烧录、未上机。

## 6. 证据

见 `evidence/`：

- `cam-hal-total-cnt.txt`
- `esp-camera-reset-sequence.txt`
- `mega-ccm-reset-and-registers.txt`
- `vendor-demo-pin-map.txt`
- `esphome-camera-defaults.txt`
- `schematic-camera-control.txt`

## 7. 未覆盖项与风险

- 模组内部寄存器不可读（`mega_ccm` 的 `sensor->get_reg = NULL`，`:399`）；“保留了什么/冷启动缺什么”
  是行为推断，不是测量。
- Easyloader 固件无源码，无法确认它的初始化序列；第 1 项对照实验正是为了补这个缺口。
- 10 ms 复位脉冲是否足够未验证；若第 2 项证明它有害，修法在 `esp_camera`（复位脉宽/顺序）而非 YAML。
- 实机 `NOT RUN`、虚拟设备 `NOT RUN`；5MP / 1080p 路径、光学与电气指标不在本轮范围。
- 回滚：无（未做任何写入型改动）。
