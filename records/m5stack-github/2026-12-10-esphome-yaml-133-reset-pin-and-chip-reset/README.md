# m5stack/esphome-yaml #133 — `reset_pin` 排除，冷启动缺口定位到模组初始化

- 日期：`2026-12-10`
- 结果：`REVIEW`（源码级核对 + 作者四项运行时观察；hardware / virtual-device 均 `NOT RUN`）
- 工作类型：`issue`
- 问题来源：<https://github.com/m5stack/esphome-yaml/issues/133>，作者 `p0macs` 第六轮评论
  （`2026-12-10T14:34:10Z`：Easyloader 断电仍工作；去掉 `reset_pin` 后冷启动仍失败；
  "Reset device" 会破坏已工作的流；vflip ON/OFF 无差别）
- 源码版本：ESPHome `2026.11.2`（固定 `espressif/esp32-camera` `v2.1.7`）
- 环境：macOS 主机只读核对；本机 Device Service `/api/v1/devices` 45 个 profile，
  无 `unit-cams3-5mp`（相机板只有 `AtomS3R-CAM`、`TimerCamera`）

## 结论

1. **`reset_pin` 不是触发条件。** 它只控制 GPIO21 的 10 ms 脉冲（`esp_camera.c:219-222`）；
   `esp_camera_init()` 在探测结束时还会无条件调用传感器驱动自己的复位（`esp_camera.c:276`），
   对该 PID 是 SCCB 写 `0x0102←0x00`、`0x0102←0x01` 再等 1 s（`mega_ccm.c:56-63`）。
   去掉 `reset_pin` 只去掉两路复位中的一路，无法改变冷启动结果——与作者第 2 项一致。
2. **这条 SCCB 写入并不清掉“能让流工作”的状态。** “Easyloader → ESPHome” 的那次开机同样执行了
   `0x0102` 写入，之后仍能出图；因此真正丢失该状态的是模组断电（第 1 项：Easyloader 断电后仍出图，
   说明硬件与供电轨正常、且厂商镜像具备完整冷启动初始化）。
3. **冷启动缺口在 ESPHome 侧。** `mega_ccm` 对该 PID 只写格式、分辨率、时钟分频、质量和少量图像控制；
   `mega_ccm_settings.h` 的 `mega_ccm_default_regs`（2 项）从未被引用，没有冷启动寄存器序列，
   `get_reg` 为 `NULL` 无法回读。冷启动时模组只得到这些局部写入，`NO-SOI` 说明 VSYNC 后
   前 32 字节不是 `FF D8 FF`。
4. **vflip 无差别是同一结论的旁证。** ESPHome 在 init 后通过 `set_vflip`/`set_hmirror` 写
   `0x012B`/`0x012C`（`esp32_camera.cpp:522-523`）；ON/OFF 图像完全一致说明至少一项写在
   该模组上无效，因此不能把“驱动写了 `0x0120`/`0x0121`”当作“冷模组已进入 JPEG”的证据。
5. **唯一未决点是第 3 项的配置状态**：若当时仍带 `reset_pin: GPIO21`，按钮复位会重跑同一 init
   并再次拉低 GPIO21，模组回到默认态 → `NO-SOI`，与全部现象自洽；若已去掉 `reset_pin`，
   则普通芯片复位也会丢状态，上一轮“状态留在模组里”的表述在该情形下过强。评论中已就此提问，
   并给出两条可判别的复位路径和同 build 两份启动日志的取证要求。

## 关键证据

- 每次 init 的 SCCB 复位：`evidence/esp-camera-soft-reset.txt`（`esp_camera.c:273-276`、`mega_ccm.c:56-63`）
- `mega_ccm` 寄存器面与无初始化表：`evidence/mega-ccm-register-surface.txt`
- ESPHome 写入图像设置：`evidence/esphome-camera-apply-settings.txt`（`esp32_camera.cpp:522-526`）
- 作者第六轮原文：`evidence/author-comment-17.txt`
- 实机与虚拟设备均 `NOT RUN`：无该机型，Device Service 45 个 profile 中无对应项

## 文件

- `report.md`：四项观察与三种候选解释的排除链、下一轮判别实验
- `run.json`：结构化记录
- `evidence/`：源码摘录与作者评论原文

## 未覆盖项

- 模组寄存器不可读（`get_reg == NULL`），“冷模组处于哪种模式”是从 `NO-SOI` 推出的，不是测量结果。
- 第 3 项测试是否仍带 `reset_pin` 未知，这是本轮唯一影响结论的分叉，已在评论中索取。
- 厂商 Easyloader 为预编译镜像，其冷启动初始化序列仍未取得；评论中已向维护者索取源码/初始化表。
- 实机与虚拟设备均 `NOT RUN`。
