# m5stack/esphome-yaml PR #150 Fix color of printed values to black 报告

## 背景

- 来源：<https://github.com/m5stack/esphome-yaml/pull/150>，作者 `crisobal`，PR 状态 OPEN，读取时无已有评论。
- 现象或需求：作者报告 Air Quality V1.1 的显示在不指定颜色时输出不可读，PR 在所有打印文本的 lambda 调用中显式加入 `Color::BLACK`。
- 目标：只读复核该修复是否正确、是否完整，并给出可公开的证据。

## 结论

- 状态：`PASS`（build + host-level test + code-level verification；virtual-device 与实机 `NOT RUN`）。
- 根因或关键判断：
  - ESPHome 显示 API 的 `print(x, y, font, text)`、`printf(x, y, font, fmt, ...)` 与 `strftime(x, y, font, fmt, time)` 重载默认使用 `COLOR_ON`；`COLOR_ON` 定义为 `Color(255,255,255,255)`。
  - `epaper_spi` 的 `EPaperBase::clear()` 以 `COLOR_ON` 填充为白色；`draw_pixel_at()` 使用 `color_to_mono()`（Rec.601 luma ≥ 128 记为 1=白）。
  - 字体 `Font::print()` 会把字形颜色与默认背景 `COLOR_OFF`（黑色透明）按覆盖度混合：满覆盖字形像素为白色，与白色缓冲相同；抗锯齿边缘为中间灰阶，部分 luma 低于阈值时变黑，因此屏幕上只剩浅浅的轮廓线，不可读。
  - PR 对所有文本调用显式传 `Color::BLACK`，满覆盖像素 luma=0 映射到黑色墨水，输出实心黑字。
- 改动范围：仅 `common/air-quality-v1-rev1-base.yaml` 三个页面的 31 处 `it.print` / `it.printf` / `it.strftime` 调用，新增 `Color::BLACK` 参数；无其他配置或组件改动。

## 证据

### 代码或配置

- PR head `0fb00c61e16cc36500e7933f3304542d9bc05680`，base main `5aee91f68bcb5fb11a54a77591eb620708b1d616`。
- `common/air-quality-v1-rev1-base.yaml` 第 248-289 行：
  - `main_page`：第 248-260 行，10 处调用；
  - `detail_page`：第 264-276 行，13 处调用；
  - `about_page`：第 280-289 行，8 处调用。
  - 脚本核对 31/31 处调用均包含 `Color::BLACK`，无遗漏；参数顺序符合 ESPHome 的 `(x, y, font, Color, ...)` 重载。
- ESPHome 源码核对（2026.11.2 标签）：
  - `esphome/components/display/display.h`：`COLOR_OFF(0,0,0,0)`、`COLOR_ON(255,255,255,255)`；
  - `esphome/components/display/display.cpp`：无颜色 `print`/`printf`/`strftime` 重载传入 `COLOR_ON`；
  - `esphome/components/font/font.cpp` 第 226-253 行：抗锯齿按 `color` 与 `background` 线性混合像素；
  - `esphome/components/epaper_spi/epaper_spi.h` 的 `clear()`/`fill()`、`epaper_spi.cpp` 第 430-442 行 `draw_pixel_at()`、`display_color_utils.h` 第 215-216 行 `color_to_mono()`；
  - `epaper_spi/models/ssd1681.py`：`waveshare-1.54in-v2` 为 200×200 单色模型。
- 历史背景：该配置在 `846781d`（2026-12-07）从 `waveshare_epaper` 迁移到 `epaper_spi`，当前文件即在该平台下。

### 执行

- 环境：macOS arm64 主机；Docker 镜像 `ghcr.io/esphome/esphome:2026.11.3` 做真实 ESP32-S3 factory 配置校验与编译；本地 `uvx --offline --from esphome==2026.11.2` 做 host 平台 + SDL 200×200 无头渲染 A/B。
- 命令（真实构建）：
  ```bash
  esphome config examples/kit/air-quality-v1-rev1.factory.yaml
  esphome compile examples/kit/air-quality-v1-rev1.factory.yaml
  ```
  结果：两条命令 rc=0；`Configuration is valid!`；`Successfully compiled program.`；RAM 40.6%（138791/341760 bytes），Flash 35.1%（1382035/3932160 bytes）；`firmware.factory.bin` 1,447,680 bytes，SHA-256 `060b398b6e4edd7f8af34dac3efc38a09b891c07d7443592f4403304d628fd8d`。唯一警告是既有的 `provisioning` 无 station 凭据提示，与本 PR 无关。
- 命令（主机渲染 A/B）：`code/preview-base.yaml` 与 `code/preview-pr.yaml` 复用仓库字体与 `main_page`/`detail_page` lambda，加入 `it.fill(Color::WHITE)` 模拟电子纸白底，stub 传感器与时间实体；ESPHome 2026.11.2 编译并运行程序，两次均 rc=0 并写出快照。
  - base：main/detail 页非白像素分别为 2257 / 4046，其中暗像素 952 / 1592，共 15 级灰阶，肉眼仅见淡灰描边（`evidence/base-main-page.png`、`evidence/base-detail-page.png`）。
  - PR head：main/detail 页非白像素分别为 4831 / 5720，全部为黑像素，仅黑白两色，文字为实心黑色（`evidence/pr-main-page.png`、`evidence/pr-detail-page.png`）。
- 虚拟设备检查：调用本机 Device Service `GET /api/v1/devices`，共 43 个 profile（`atom-echo` … `unit-c6l`，含 `papercolor`、`papermono`、`paperdiy`、`papers3`、`m5paper`），无 `air-quality-v1-rev1` 或同板型/同屏幕的 profile，因此没有可用的匹配虚拟设备，未伪造虚拟设备证据。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | PASS | ESPHome 2026.11.3 `config` 与 `compile` 通过，factory bin 生成；RAM 40.6%、Flash 35.1% |
| transport | NOT RUN | 仅静态/主机渲染，无设备烧录与通信链路 |
| device_response | NOT RUN | 无匹配虚拟设备与实机，未运行传感器/显示驱动初始化 |
| data_behavior | NOT RUN | 未在设备上运行传感器数据刷新 |
| visual_or_physical | PARTIAL | 主机 SDL 白底 A/B 证明默认白字只剩灰色轮廓、PR 黑字实心可读；真实电子纸显示与刷新 `NOT RUN` |
| review | PASS | 31/31 处调用完整覆盖，颜色参数与 API 签名匹配，根因链与源码一致 |

## 验证边界

- **未使用虚拟机验证的原因**：本机 Device Service 43 个 profile 中没有 Air Quality V1.1（自定义 ESP32-S3 + Waveshare 1.54in-v2 epaper SPI）的匹配 profile；现有电子纸 profile 的板卡引脚和外设不同，不能运行该 factory 固件。
- `about_page` 未做主机截图（需要 Wi-Fi/API stub），但它已包含在真实固件编译中，且 8 处调用经源码核对均带 `Color::BLACK`。
- 主机渲染仅用于验证显示 API 颜色行为，不等同于电子纸面板的灰阶/刷新波形验证。
- 只验证了 ESPHome `2026.11.3` 的完整配置构建（配置声明 `min_version: 2026.11.0`）；未单独测试 `2026.12.x`，但所用均为既有颜色参数重载。

## 风险与回滚

- 无上游写入、无关闭 PR、无 push；本次仅只读复核和发表一条评论。
- 若需回滚：撤回 `Color::BLACK` 参数即可恢复原行为，但会重新出现不可读白字问题；无其他副作用。
