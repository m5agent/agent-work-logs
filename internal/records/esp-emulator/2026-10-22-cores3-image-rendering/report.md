# CoreS3 UIFlow2 图像条纹调查报告

## 背景

其他审查工作流上传 CoreS3 UIFlow2 固件后，启动菜单顶部标题栏和图标区域
出现稳定条纹。用户要求判断是模拟器数据路径还是上传固件问题。

对象：

- 虚拟设备：CoreS3 / `m5cores3` / ILI9342C；
- 分辨率：320×240；
- 参考固件：官方 UIFlow2 v2.5.3；
- 上传固件：UIFlow2 v2.5.1；
- 验证方式：QEMU framebuffer、QEMU panel memory dump、最小 PNG 探针。

## 结论

条纹不是上传固件独有，也不是 QMP 截图转换导致：

- 用户截图与上传固件帧逐像素完全一致；
- reference 固件帧与上传固件帧 PNG SHA-256 完全一致；
- panel 模型内存 dump 与 QMP screendump 逐像素完全一致；
- 连续稳定帧不随抓帧时刻变化。

最小探针进一步确认问题位于 UIFlow2/M5GFX 的图像解码/转换路径：

- 普通 RGB PNG（color type 2）正确显示；
- RGBA PNG（color type 6）复现条纹，即使 alpha 全为 255；
- 普通文字、矩形和自定义不透明图形正常。

当前证据只能说明“模拟器图像合成路径存在边界”，不能说明上传固件有缺陷，
也不能把该现象外推为真实 CoreS3 的显示行为。

## 证据

### 原图对照

文件：

- `evidence/user-cores3-stripes.png`
- `evidence/uploaded-firmware-frame.png`
- `evidence/reference-firmware-frame.png`

像素比较：

```text
user-vs-uploaded diff_pixels=0 max_delta=0
reference-frame sha256 = uploaded-frame sha256
```

### 面板数据路径

`evidence/panel-memory-raw.ppm` 来自 QEMU panel model 的内存 dump。
与 QMP `/frame.png` 的 canonical RGB 比较：

```text
panel-vs-screendump diff_pixels=0 max_delta=0
```

因此条纹已在 panel memory 中，截图读取、PPM padding 和 PNG 编码均不是
根因。

### 最小图像探针

`code/rgb_png_probe.py` 使用普通 RGB PNG，画面正常。

`code/rgba_png_probe.py` 使用 RGBA PNG，所有 alpha 均为 255，仍出现
与 UIFlow 菜单类似的条纹。对应复现图：

```text
evidence/rgb-png-control-clean.png
evidence/rgba-png-repro-stripes.png
```

UIFlow CoreS3 启动菜单的标题栏和图标由 `M5.Lcd.drawImage` 及
`widgets.Image` 加载调色板 PNG；资源中包含 `tRNS` 透明表：

```text
/system/cores3/Title/title_blue.png
/system/cores3/WiFi/*.png
/system/cores3/Server/*.png
/system/cores3/Battery/*.png
```

这与最小 RGB/RGBA 对照的边界一致。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | PASS | QEMU 可启动 CoreS3 reference 与上传固件 |
| transport | PASS | ESP32-S3 ROM/串口与 QMP framebuffer 可用 |
| device_response | PASS | UI 页面可渲染，触摸/功能矩阵已有历史验证 |
| data_behavior | PARTIAL | 普通 RGB PNG 正常，RGBA/调色板 PNG 条纹 |
| visual_or_physical | FAIL | UIFlow 启动菜单顶部图像不符合官方参考 |
| real hardware | NOT RUN | 未烧录真实 CoreS3 |

## 修复边界

未提交临时 panel-read 实验代码。该实验没有改变 opaque RGBA 复现结果，
因此不能作为修复或能力声明。后续应重点检查：

- M5GFX `png_draw_alpha_callback()` 的 bgra8888 行数据；
- `pushImage()` 的 source width/stride 和 destination depth；
- QEMU PSRAM/cache 与图像 DMA source buffer 的一致性；
- 真实 CoreS3 使用同一 RGBA 探针的结果。

## 风险与回滚

- 风险：把条纹当成待审固件缺陷会误判审查结论；
- 风险：用 host 端替换图片会伪造画面，不能作为固件证据；
- 当前无源码修复，无回滚对象；
- 已停止调查阶段创建的 CoreS3/临时管理 session，服务恢复 `0/8 active`。
