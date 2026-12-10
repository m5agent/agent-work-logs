# m5stack/esphome-yaml #133 — 工厂固件默认 FHD 触发 FB-OVF，资产本身无法出图

- 日期：`2026-12-11`
- 结果：`REVIEW`（作者四份实机日志 + 发布资产二进制与源码级核对；hardware / virtual-device 均 `NOT RUN`）
- 工作类型：`issue`
- 问题来源：<https://github.com/m5stack/esphome-yaml/issues/133>，作者 `p0macs` 第七轮评论
  （`2026-12-10T19:29:40Z`：刷 `unit-cams3-5mp.factory.bin` 后仍 `invalid frame`，
  附四份 ESPHome Web 日志、设备照片与购买时间）
- 源码/固件版本：ESPHome `2026.11.0` / `2026.11.2`（固定 `espressif/esp32-camera` `v2.1.7`），
  发布资产 `unit-cams3-5mp.factory.bin` sha256 `f5301741fec09569c7578d9cf49cf6a5aa7e46dd4fcf99717c2f8f9fc89363bc`
- 环境：macOS 主机只读核对；本机 Device Service `/api/v1/devices` 45 个 profile，
  无 `unit-cams3-5mp`（相机板只有 `AtomS3R-CAM`、`AtomS3R-M12`、`TimerCamera`）

## 结论

1. **工厂镜像在默认分辨率下无法出图，原因是帧缓冲不够，不是刷写方式。**
   日志 3（Easyloader 后刷工厂、未复位）出现 **229 条 `cam_hal: FB-OVF`**。
   `FB-OVF` 是无条件 `ets_printf`（`cam_hal.c:299/377`），任何编译日志级别都会打印；
   它表示正在组装的帧超过 `fb_size`。该资产启动分辨率为 `1920x1080 (FHD)`，
   JPEG 默认 AUTO 尺寸为 `w*h/5 = 414,720 B`（`cam_hal.c:588`），FHD 帧比它大。
   即便模组处于 Easyloader 配好的“好状态”，工厂镜像也只会溢出。
2. **四份日志可串成一条连贯序列。** 日志 1（工厂覆盖在作者失败的构建上）无帧；
   日志 2（Easyloader 自身，ESP-IDF 5.1.4 / 2024-08 构建，自有 `camera init`）；
   日志 3（工厂覆盖在可用的模组状态上）帧到达但溢出；日志 4（芯片复位后）又回到无帧。
   这与上一轮“好状态在模组侧、芯片复位/断电丢失”的判断一致，并新增了资产缓冲缺陷。
3. **日志 4 对 NO-SOI 分支是盲的。** 发布资产二进制里有 `FB-OVF`/`DMA overflow`/`FB-SIZE`，
   但没有任何 `NO-SOI` 或 `Allocating` 字符串。`logger: level: DEBUG` 只影响 ESPHome logger；
   IDF 编译期等级取 `esp32: framework: log_level`，默认 `ERROR`（`esp32/__init__.py:2288,3550`），
   因此 `CAM_WARN_THROTTLE` 的 NO-SOI 输出（`cam_hal.c:118-130`）与 INFO 级 `Allocating`
   （`:501`）都没有编进镜像。复位后没有 `FB-OVF` 只能排除溢出，不能区分 NO-SOI 与完全无帧。
4. **二进制中找不到自定义 JPEG 尺寸常量**（76800/307200/414720/2073600 均未出现），
   与 AUTO 推断一致；但无法从 bin 直接读出 sdkconfig，故 414,720 B 仍标为推断值。
5. **附带观察（独立小缺陷）**：工厂 YAML 的 `cam_apply` 在 `esp32_camera` setup 之前执行，
   日志 1/4 有 `[D][cam_ctl:272]: no sensor yet`；同一次 dump 里 UI 初始 Vertical Flip 为 ON、
   而相机状态为 OFF。UI 初始值没有落到 sensor 上，建议随工厂镜像一起修。

## 关键证据

- 四份日志统计（行数、sha256、FB-OVF/NO-SOI 计数）：`evidence/factory-logs-summary.txt`
- 发布资产字符串与分辨率选项：`evidence/factory-binary-strings.txt`
- `cam_hal.c` v2.1.7 缓冲计算、FB-OVF、NO-SOI 编译门：`evidence/cam-hal-buffer-and-fbovf.txt`
- ESPHome IDF 日志级别与相机驱动 pin：`evidence/esp32-log-level.txt`
- 作者第七轮原文：`evidence/author-comment-18.txt`

## 文件

- `report.md`：日志序列分析、二进制核对、可执行判别步骤
- `run.json`：结构化记录
- `evidence/`：日志统计、二进制字符串、源码摘录、作者原文

## 未覆盖项

- 无该机型实机：FHD 帧实际字节数与资产 sdkconfig 均未测得；`FB-OVF` 只证明“缓冲 < 帧”。
- 未验证运行时把工厂镜像分辨率改到 VGA 是否能恢复出图（需作者操作）。
- 冷启动初始化缺口未解：若工厂镜像在 VGA 下断电仍失败，才能证明 M5 自有固件同样缺 `mega_ccm` 冷启动序列。
- virtual-device `NOT RUN`：Device Service 无该机型 profile，模拟器不建模 DVP/PY260 取帧。
