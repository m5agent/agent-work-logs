# M5GFX #482：writePixels() 长度 <= 0 与整滚动区 scroll() 边缘修复

- 日期：`2026-12-29`
- 结果：`PASS`（`virtual-device validation` + `host-level test` + `code-level verification`；实机 `NOT RUN`）
- 工作类型：`pr_review`
- 问题来源：[m5stack/M5GFX#482](https://github.com/m5stack/M5GFX/pull/482)
  「Fix writePixels() with length <= 0 and full-size scroll()」，作者 `ainyan03`，英文，OPEN；
  处理前 comments / reviews 为 0 / 0
- 源码：PR head `7704769d248e3880407e4da8298e6f3d0facd802`
  （base `51114dee0a17cf212f521151754777d6287c2b19`；首个提交
  `1cda60b5f1165d95fdeff7b7b616fd7ee65752d8b`）；2 提交，2 文件，+13/-12
- 环境：macOS arm64；ESP-IDF v6.1（esp32s3，16 MiB flash DIO / 8 MiB OPI PSRAM 80 MHz）；
  Apple clang 21.0.0（host ASan）；Device Service `stopwatch` profile（`esp32sim`，466x466 CO5300）

## 结论

两处修复都正确，未发现阻塞合并的问题。

- `writePixels()` / `writePixelsDMA()` / `writeIndexedPixels()` 在 `len < 1` 时提前返回；host ASan
  对照确认 base 在 `write_zero` 触发 `BUS`（`Panel_Sprite::writePixels`，`LGFX_Sprite.inl:401`），
  `write_negative` 触发 `heap-buffer-overflow` 写越界；head 的全部 8 项测试通过且画面不变。
- `scroll()` 在 `w < 1 || h < 1` 时于 `startWrite()`/`endWrite()` 内用
  `writeFillRectPreclipped()` 清空整个滚动区（忽略 clip rect），并去掉多余的 `w && h` 判断。
  StopWatch 虚拟设备上 head 8/8 通过；base 在 `scroll_edge_display` 产生滚动区外一行 3 个白点、
  `scroll_beyond_clip_display` 留下 4400 个未清像素、`scroll_beyond_clip_sprite` 18 项失败，
  并在 `scroll_edge_sprite` 因 `h == 0` 触发 `StoreProhibited` panic（`LGFXBase.cpp:1818` →
  `Panel_Sprite::writeFillRectPreclipped`，`LGFX_Sprite.inl:212`）。
- 正常路径无回归：`write_valid` 与 `scroll_normal` 在 base/head 上均通过，正常滚动画布摘要
  同为 `65a5ddb5`；PR CI 38/38 通过。

证据等级：`virtual-device validation`（esp32sim StopWatch）＋ `host-level test`（ASan A/B）＋
`code-level verification`。`hardware validation`：`NOT RUN`。

## 关键证据

- PR 元数据、diff、CI：`evidence/pr482-metadata.json`、`evidence/pr482.diff`、`evidence/ci-summary.txt`
- 构建产物与 SHA256：`evidence/build-summary.txt`
- 虚拟设备会话与画面：`evidence/virtual-device-summary.json`，串口摘要
  `evidence/serial-head-summary.txt` / `serial-base-summary.txt`，原始串口与帧在 `evidence/device/`
- base panic 符号化：`evidence/base-crash-symbolization.txt`
- host ASan 对照汇总与完整日志：`evidence/host-summary.txt`、`evidence/host/`
- 实时 profile 检查记录：`evidence/device-profile.txt`

## 文件

- `report.md`：完整评审报告、代码位置、复现步骤与边界
- `run.json`：结构化记录
- `evidence/`：PR 元数据、diff、CI、构建、host/虚拟设备日志与帧
- `code/`：host 测试 harness、ESP-IDF 测试工程源码、脱敏后的设备运行脚本

## 未覆盖项

- `hardware validation`：`NOT RUN`；无实体设备，SPI/面板电气时序与实机波形未验证。
- LCD 面板事务路径：本次虚拟设备使用 M5StopWatch（`Panel_AMOLED_Framebuffer` 帧缓冲面板路径），
  `scroll()` 修复中为 LCD 面板补上的 `startWrite()`/`endWrite()` 事务行为只做代码级核对，
  未在独立 LCD 面板 profile 上运行时观测。
- `writePixelsDMA()` 在合法长度下的实际 DMA 传输/完成时序未单独验证；本次只验证了 `len <= 0`
  时提前返回、无 DMA 发起且画布不变。
- 其他具体面板实现（SPI LCD、EPD、M5HDMI 等）未逐一运行时覆盖；本地构建仅 ESP-IDF v6.1
  esp32s3，其他工具链构建由 PR CI 覆盖。

## 已发布回复

- <https://github.com/m5stack/M5GFX/pull/482#issuecomment-8188735984>（1 条，英文；PR 保持 OPEN，未 close、未 push、未改他人仓库）
