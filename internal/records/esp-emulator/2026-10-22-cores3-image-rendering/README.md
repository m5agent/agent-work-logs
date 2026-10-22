# CoreS3 UIFlow2 图像条纹边界

- 日期：`2026-10-22`
- 结果：`PARTIAL`
- 工作类型：`service_debug`
- 问题来源：第三方审查工作流上传 CoreS3 UIFlow2 固件后，启动菜单顶部图标出现条纹
- 源码版本：`m5agent/m5stack-esp-emulator @ 2368007b1b0eb791f185c0f5d057405f8d4b1346`
- 环境：macOS Apple Silicon；QEMU `m5cores3`；无真机

## 结论

已确认条纹不是上传固件独有，也不是 QMP 截图或 PPM 行对齐问题。CoreS3
reference 固件生成相同像素；面板模型内存 dump 与 QMP `screendump` 逐像素
完全一致。

进一步用最小图像探针将问题收敛到 UIFlow2/M5GFX 的调色板/透明 PNG
图像合成路径：

- 普通 RGB PNG（color type 2）显示正常；
- RGBA PNG（color type 6，即使所有 alpha=255）复现相同条纹；
- 文字、矩形、不透明鹈鹕动画正常。

因此当前不能把条纹归因于待审固件；修复点应在图像解码/像素转换路径，
而不是 QMP framebuffer 读取或 ILI9342 最终显存 sink。

## 关键证据

- 用户截图与上传固件帧：320×240 RGB，逐像素差异 `0`；
- reference 固件帧与上传固件帧：PNG SHA-256 完全相同；
- panel memory PPM 与 QMP screendump：逐像素差异 `0`；
- RGB PNG 对照干净，RGBA PNG 最小用例复现条纹。

## 文件

- `report.md`：完整调查与边界
- `run.json`：结构化记录
- `evidence/`：原始帧、panel dump 和像素比较
- `code/`：RGB/RGBA PNG 最小复现探针
- `patches/`：本次未形成可用修复

## 未覆盖项

- 未在真实 CoreS3 上复测同一最小探针；
- 未完成 M5GFX PNG/alpha 像素转换修复；
- 未验证 PSRAM/cache 与图像行 stride 的最终关系；
- 不把当前结论外推为真机渲染缺陷。
