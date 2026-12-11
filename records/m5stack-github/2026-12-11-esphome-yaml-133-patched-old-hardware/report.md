# esphome-yaml #133 第九轮：旧批次补丁仍无帧

## 1. 背景

作者 `p0macs` 在 `2026-12-11T11:54:34Z`（comment `7619572879`）报告：

- 刷了 `@parker-int64` 提供的 pre-built patched 固件，仍然得到
  `Got invalid frame from camera!`；
- HA 里实体正常，只有图像没有；streaming on/off、LED on/off、resolution change
  这些控件有反应；
- 他自己按同一份 YAML 构建，行为与 pre-built 版本一致。

附件：
- 日志 <https://github.com/user-attachments/files/36214087/ESP.Device-logs-patched.txt>
- 补丁 <https://github.com/user-attachments/files/36195167/unit-cams3-5mp-patched.zip>

这是在上轮“工厂固件 FHD 溢出 + 运行时改分辨率不恢复”之后，维护者给出旧批次补丁的
第一次实机回执。需要判断：补丁是否覆盖了旧批次初始化缺口，以及下一步该由谁做什么。

## 2. 本轮新增证据

### 2.1 版本探测确认旧批次

日志第 39 行：

```text
[12:43:10][I][cam_ver:032]: PY260 0x0200 = 0xFF (old hardware)
```

M5Stack 官方 Arduino 文档对 Unit CamS3-5MP 的判定是：`0x0200` 读 `0x01` 为新硬件，
读 `0xFF` 为旧硬件。`cam_ver` 在 `on_boot` 优先级 800 执行，早于
`esp32_camera::setup()`（DATA=600），因此这是在驱动初始化之前读到的模组状态。
读操作走 ESPHome `i2c` 的 `write_readv`，不经过补丁的 `SCCB_Write16` 包装。

结论：版本探测逻辑正确，本次运行确实走旧批次路径；不能把问题归因于“新批次配置误刷”。

### 2.2 仍然没有帧，不是 HA 显示问题

日志中相机组件初始化成功：

```text
[12:43:11][C][component:164]: Setup esp32_camera took 1051ms
[12:43:12][C][i2c:034]: Found device at address 0x1F
[12:43:12][C][psram:020]:   Size: 8192 KB
[12:43:12][C][esp32_camera:143]:   Resolution: 1920x1080 (FHD)
```

但之后只有：

```text
[12:43:20][W][esp32_camera:254]: Got invalid frame from camera!
[12:43:24][W][esp32_camera:254]: Got invalid frame from camera!
[12:43:28][W][esp32_camera:254]: Got invalid frame from camera!
```

日志只覆盖启动后约 18 秒（`12:43:10` 启动，`12:43:28` 结束），60 秒统计行
`Received N images in last 60s` 本来就不会出现；这里的判据是启动后每约 4 秒一次
`Got invalid frame`，没有任何一帧成功。`Got invalid frame` 是 `esp32_camera` 在驱动
4 秒取帧超时、拿到 `NULL` 时打印的，不是 HA API 或前端丢图。
因此“HA 里其他控件正常、只有图像没有”是结果：实体状态和 GPIO/LED 可以工作，
但没有帧可供显示。

### 2.3 FHD 缓冲溢出已经被排除

patched YAML 把 JPEG 缓冲固定为 1 MB：

```yaml
cam_jpeg_recv_bytes: "1048576"
...
CONFIG_CAMERA_JPEG_MODE_FRAME_SIZE_AUTO: "n"
CONFIG_CAMERA_JPEG_MODE_FRAME_SIZE_CUSTOM: "y"
CONFIG_CAMERA_JPEG_MODE_FRAME_SIZE: "${cam_jpeg_recv_bytes}"
```

`FB-OVF` 在 `cam_hal.c:299/377` 是无条件 `ets_printf`，并且 patched 二进制里存在
`FB-OVF` 字符串；本次日志一次都没有出现。结合启动后没有任何一帧成功，可以判断：
这一启动不是“帧到了但大于缓冲”，而是“模组没有交出有效 JPEG”。

### 2.4 补丁的旧硬件处理只是 SCCB 写过滤

补丁的 `unit-cams3-5mp-sccb-wrap.c` 只做三件事：

- `slv_addr == 0x1F` 且 `reg == 0x0200`（SYSTEM_CLK_DIV）时直接返回 0；
- `reg == 0x0201`（SYSTEM_PLL_DIV）时直接返回 0；
- `reg == 0x012A`（IMAGE_QUALITY）且 `data > 0x02` 时压到 `0x02`；
- 其余转给 `__real_SCCB_Write16`。

但上游 v2.1.7 的 `mega_ccm.c` 在每个 `set_framesize` 分支里都会写这两个时钟寄存器：

```c
case FRAMESIZE_FHD:
    ret = write_reg(sensor->slv_addr, RESOLUTION_REG, 0x05); //1920x1080
    ret += write_reg(sensor->slv_addr, SYSTEM_CLK_DIV_REG, 0x02); // set system clk
    ret += write_reg(sensor->slv_addr, SYSTEM_PLL_DIV_REG, 0x01); // set system pll
break;
```

（`mega_ccm.c:99-126`；QVGA/VGA/HD/UXGA 同样写入。）补丁返回成功但不写，
并没有按旧批次要求配置时钟/PLL；它只是让驱动“以为写成功了”。本次日志证明：
这个过滤没有恢复出帧。需要强调：这是“不足以复现厂商初始化”，不是“已经证明补丁
一定反向破坏了时钟”——补丁是否实际链接也未能从 zip 确认（见 4.2）。

### 2.5 厂商旧硬件支持是另一份驱动库

M5Stack 的 Arduino 文档把旧硬件处理写成“替换相机库”，不是改几个寄存器：

> 2. Old Hardware Compatibility Handling
> New hardware users can skip this step.
> Install version 3.1.0 of esp32 by Espressif Systems ...
> Download libespressif_esp32-camera.zip, extract it to obtain
> libespressif__esp32-camera.a, and replace the original file ...

（<https://docs.m5stack.com/en/arduino/m5unitcams3_5mp/program>）

对这份替换库做只读检查：

- `libespressif__esp32-camera.a` sha256
  `7474abc6793c14cfbb92d3dcf5679071e089e238b835ba9cb26b9fa26cc12adc`，2024-08-18；
- `mega_ccm.c.obj` 导出/本地符号包含 `get_reg`、`set_reg`、`set_flip`、`set_mirror`、
  `set_exposure_ctrl`、`reset`，入口是 `mega_ccm_detect`/`mega_ccm_init`；
- 上游 v2.1.7 的 `mega_ccm.c` 使用 `set_hmirror`/`set_vflip`，并把
  `sensor->get_reg`、`sensor->set_reg` 设为 `NULL`（`mega_ccm.c:399-400`）；
- 上游的 `mega_ccm_default_regs`（`mega_ccm_settings.h`）在整棵树里只有定义，
  没有任何引用。

这些差异说明：旧批次依赖的是驱动层的寄存器访问/初始化行为，YAML 里包一层
`SCCB_Write16` 无法等价替代。至少需要把替换库的 `mega_ccm` 初始化/寄存器处理移植到
ESPHome 的 managed component，或提供一个等价的 patched component。

### 2.6 当前构建看不到 NO-SOI

`cam_hal.c` 的 `NO-SOI` 输出受编译期门控：

```c
#if CONFIG_LOG_DEFAULT_LEVEL >= 2
#define CAM_WARN_THROTTLE(counter, first) ...
#else
#define CAM_WARN_THROTTLE(counter, first) do { (void)(counter); } while (0)
#endif
```

`CONFIG_LOG_DEFAULT_LEVEL` 来自 `esp32: framework: log_level`，ESPHome 2026.11 的默认值
是 `ERROR`（`esp32/__init__.py:2295`），即 1，不满足 `>= 2`。`logger: level: DEBUG`
只改 ESPHome logger 的运行时级别，不改变这个编译期宏。

patched 二进制里 `NO-SOI` 和 `Allocating` 字符串都不存在，`FB-OVF` 存在，和上述门控
一致。因此本次日志不能区分：

- 模组完全没有输出任何数据；
- 模组输出了数据，但首块没有 `FF D8 FF`（NO-SOI，`cam_hal.c:149/162`）。

下一次构建加：

```yaml
esp32:
  framework:
    log_level: DEBUG
```

（`WARN` 也满足 `>= 2`，但 `DEBUG` 还能看到 `Allocating` 和更多驱动细节。）
这样一次启动就能把两类失败分开。

### 2.7 仓库 main 的 base 仍是上游处理

PR #136（`2026-12-11T09:05:19Z` 合并）新增了
`common/unit-cams3-5mp-base.yaml` 和 `examples/camera/unit-cams3-5mp.factory.yaml`，
但 PR 描述明确说：“Unit CamS3 5MP: base and factory. The PY260 register handling is
unchanged, and the sdkconfig is byte-identical to the old example.”

当前 base 仍然：

- 以 `1920x1080` 启动；
- 1 MB JPEG 缓冲；
- `logger: level: DEBUG`；
- 没有 `build_flags`/`--wrap`、没有 SCCB wrapper、没有 `cam_ver` 探测。

所以仓库里公开的 factory 配置不会修复 `0x0200 = 0xFF` 的旧批次；作者手里 zip 的
wrapper 是仓库外的临时补丁。

### 2.8 维护者回复（2026-12-11T12:04:32Z）

`parker-int64` 在作者回执后 10 分钟回复（comment `7619842074`）：

```text
The log confirmed what I thought previously, suggesting that this is a old hardware:
[12:43:10][I][cam_ver:032]: PY260 0x0200 = 0xFF (old hardware)

Well, we might need to locate exact old model to perform compatibility tests.
The new esp-camera library is not compatible with this old hardware's register layout.
```

这与本记录的判读一致：旧批次硬件 + 新 esp-camera 驱动不兼容，缺口在驱动/寄存器布局，
不在 YAML。维护者已经明确接手“找同款旧硬件做兼容性测试”，并确认需要兼容性测试而不是
让作者继续换配置。因此本轮不再向 issue 追加 m5agent 评论；本记录保留可复用的证据和
建议，供后续实现或复核使用。

## 3. 判断与建议

### 3.1 结论

这不是作者刷写、HA 或 YAML 参数的问题。旧批次硬件在 ESPHome 上游 `mega_ccm` 下
缺少厂商的初始化/寄存器处理；维护者给的 YAML SCCB 过滤没有补上这个缺口。作者已经
用 pre-built 和自建两份产物复现了同一失败，排除了单次构建/烧录偶然性。

### 3.2 作者侧可做的最小实验

1. **把启动分辨率改成 QVGA 再冷启动**：

   ```yaml
   substitutions:
     cam_frame_width: 320
     cam_frame_height: 240
     cam_jpeg_recv_bytes: "1048576"   # 可以保留 1 MB，QVGA 只需 76800
   ```

   当前构建以 FHD 启动；运行时改分辨率只调用 `set_framesize`，不会重新初始化模组，
   也不会重分配缓冲。厂商 `CameraWebServer` 对这块板使用 `FRAMESIZE_QVGA`，
   issue #91 也把 QVGA 作为可靠模式。这个实验只改启动值，成本最低，能回答
   “补丁的初始化路径在 QVGA 下是否可用”。

2. **加 `framework: log_level: DEBUG` 重编一次**，拿一份带 `cam_hal` 行的日志。
   如果出现 `NO-SOI`，说明有数据但首块不是 JPEG 头；如果连 `Allocating` 都没有，
   说明构建/驱动没有走到取帧路径。两种结果对维护者定位都足够。

3. 如果 QVGA 冷启动仍失败，不必继续在分辨率上刷机；把日志交给维护者，
   下一步是驱动移植。

### 3.3 维护者侧（@parker-int64）

- 旧批次路径需要移植 M5 替换库的 `mega_ccm` 初始化/寄存器处理，或提供 patched
  component；仅过滤 `0x0200`/`0x0201` 不够。
- 公开的 `unit-cams3-5mp` base/factory 仍是上游处理；如果短期不能移植，至少应在
  文档/发布说明里写清“旧批次（`0x0200 = 0xFF`）不在该资产支持范围”，避免继续
  让用户刷同一个不支持的镜像。
- 若要用 QVGA 作为临时可用配置，需要把 base 的启动分辨率改成 320x240，而不是只改
  运行时 select；后者不会重建模组。

## 4. 证据等级与边界

### 4.1 证据等级

- **code-level verification**：patched YAML/二进制、`esp32-camera` v2.1.7 的
  `mega_ccm.c`/`cam_hal.c`、ESPHome 2026.11 的默认 `log_level`、M5 替换库的符号表。
- **author hardware log**：作者在同一台旧批次设备上刷 pre-built 与自建固件的日志；
  这不是我执行的 hardware validation。
- **hardware validation: NOT RUN**：本机没有 Unit CamS3-5MP。
- **virtual-device validation: NOT RUN**：Device Service 45 个 profile 中没有
  `unit-cams3-5mp`；相机板只有 `AtomS3R-CAM` 和 `TimerCamera`，且模拟器不建模
  DVP/PY260 取帧。host 侧源码/二进制核对不能算 virtual-device validation。

### 4.2 未覆盖项

- 没有执行 QVGA 冷启动，无法证明补丁在 QVGA 下是否可用。
- 没有回读 PY260 寄存器，无法确认补丁是否真的改变了写入序列。
- zip 只有 `.factory.bin`，没有 `.elf`/map，无法确认 `--wrap=SCCB_Write16` 是否
  实际链接；如果没链接，这份构建等价于上游驱动，失败原因更直接。
- 旧批次是否支持 FHD/VGA 仍未验证；只能确认厂商示例与 issue #91 把 QVGA 当可靠模式。
- 没有验证 `set_framesize` 写 `0x0200/0x0201` 在旧批次上到底是“必须写不同值”还是
  “必须跳过”；本记录只证明“跳过 + 1 MB 缓冲”这次没有出帧。

## 5. 风险与回滚

本轮只做只读检查，没有改目标仓库、没有 push 上游、没有关闭 issue、没有刷设备。
建议中的 YAML 改动只影响作者本地构建，可随时回退到原 `1920x1080` 配置；
没有不可逆操作。
