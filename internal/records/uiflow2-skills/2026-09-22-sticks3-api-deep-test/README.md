# UIFlow2 文档/skill 与 StickS3 显示·字体 API 深度实测

- 日期：`2026-09-22`
- 结果：`PARTIAL`（真机 API 覆盖完成；仍有 4 处文档缺陷待修、5 类接口因现场无外设/无网络未验证）
- 工作类型：`hardware_test`
- 问题来源：内部任务（UIFlow2 skill 文档质量 + 真机 API 验证）
- 源码版本：`m5stack/uiflow_micropython @ 44e3786b`（含 `38312aea`、`9f4966cb` 修复提交）；内置文档包 367 篇
- 环境：Apple Silicon 工作站 + 内网设备测试台架（端点已脱敏）+ M5Stack StickS3（UIFlow2 V2.5.3 本地重建版，已启用 UART REPL）

## 结论

在被测设备上完成了对 UIFlow2 显示/字体/文本参数/画布/图像/控件参数及常用外设 API 的深度实测
（230+ 次 API 调用，全部有 stdout 与命令 ID 证据），并回归验证了上一轮报告中的缺陷：
`Speaker.setVolumePercentage` 单位、`M5.Lcd.drawString` 非字体参数崩溃、ADF 音频挂死、文档 9 处语法错误、
StickS3 的 LVGL/M5UI 说明、`Mic.recordWavFile` 缺失文档 —— **均已修复**。
本轮新发现 2 处文档签名错误（`widgets/image.md`、`widgets/circle.md`）、1 处示例调用顺序错误（`system/wlan.ap.md`）
以及 4 处仍未修正的旧缺陷（I2C 引脚示例、IMU 单位标注、IR 发送示例回调、ncir2 缺括号）。
仍无法验证的是现场条件型项：Unit/HAT/Chain 外设、网络类 API、IR 接收、物理按键、USB HID 枚举。

## 关键证据

- 构建或运行：固件 `V2.5.3`（`Sep 21 2026 09:30:14`，IDF `v5.5.4-dirty`），板卡 ID `0x1a` = StickS3，REPL 探针 `exec_ok=true`。
- 实机或服务执行：分块（700 B base64）写入 `/flash/*.py` + 设备端 sha256 校验 + `import` 后调用有界函数；本轮 ≈20 个脚本全部校验通过。
- 显示/字体：22 个字体全部渲染并量测（h/w）；CJK/日/韩文本宽度 92/138/132 px；`setTextSize(1/2/3)` 宽度 51→102→153；
  bpp 1/2/4/8/16/24/32 × psram True/False 共 14 组画布全部可用；旋转 0–3 宽高正确切换；亮度 0/64/128/255 精确回读。
- 回归结论：`setVolumePercentage(50)` → volume 127 / 百分比 49.8；`drawString(..., font=1)` →
  `TypeError: font must be a font object`（设备不重启）；ADF `audio` 改为立即抛
  `OSError: audio: codec/I2S init failed (ES8311/I2S unavailable)`（不再挂死）。
- 文档回归：2543 个代码块 0 语法错误；`sticks3.md` 已注明 LVGL/M5UI 未启用；`Mic.recordWavFile` 已补文档。

## 文件

- `report.md`：完整报告（本轮发现 + 回归结论 + 未验证项）
- `run.json`：结构化记录
- `evidence/`：不适用（原始设备输出保存在内部任务工作区，未随记录发布）
- `patches/`：不适用（本轮未修改被测仓库）

## 未覆盖项

- Unit / HAT / Chain / Module 外设驱动：台架未连接任何外设（Grove 总线扫描为空）。
- 网络类 API（requests2 / socket / umqtt / modbus / ntptime）：设备无可用 AP 凭据，未联网。
- IR 接收：现场无红外遥控器（仅验证发送无异常）。
- 物理按键事件、USB HID 实际枚举：需要人工操作或 USB 主机侧观测。
