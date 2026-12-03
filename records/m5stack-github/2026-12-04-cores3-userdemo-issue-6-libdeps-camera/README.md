# m5stack/CoreS3-UserDemo #6 — `lib_deps` 拉取 esp32-camera 2.2.0 能否改变链接归档

- 日期：`2026-12-04`
- 结果：`PARTIAL`
- 工作类型：`issue`
- 问题来源：https://github.com/m5stack/CoreS3-UserDemo/issues/6
- 源码版本：`m5stack/CoreS3-UserDemo@b429684`
- 已发回复：https://github.com/m5stack/CoreS3-UserDemo/issues/6#issuecomment-7394027396
- 环境：macOS host；PlatformIO Core 6.2.0；`platform = espressif32@6.1.0`
  （Arduino-ESP32 2.0.7 / ESP-IDF 4.4.4）；无物理设备

## 结论

作者的新评论提出两条路径：推动 PlatformIO registry 收录更新版本的
`esp32-camera`，或改用在 `lib_deps` 里直连 GitHub 的
`https://github.com/espressif/esp32-camera.git#v2.2.0`。核对结果是：registry
确实只有 `1.0.0 / 2.0.0 / 2.0.4` 三个版本，但两条路径都不会改变最终链接进
固件的 `cam_hal.o`。

- 上游仓库在 `v2.2.0` tag 上的 `library.json` 仍写 `"version": "2.0.0"` 且
  `"frameworks": "espidf"`，所以 registry 列表过期属于 espressif 侧的发布问题，
  不是 PlatformIO 维护者能补的条目。
- 用该 git URL 重建 `b429684` 可以构建成功，`v2.2.0` 也下载到了
  `.pio/libdeps/M5CoreS3/esp32-camera`（`2.0.0+sha.f525707`），但它没有被编译：
  `.pio/build/M5CoreS3/lib*` 下没有 camera 库；`firmware.map` 里 `cam_hal.c.obj`
  仍然来自 `framework-arduinoespressif32/tools/sdk/esp32s3/lib/libesp32-camera.a`
  —— 也就是产生原始 backtrace 的 2 KB 预编译归档。
- 相同平台配置的最小复现工程里，PlatformIO 直接打印
  `Framework incompatible library .../esp32-camera`（`library.json` 只声明
  `espidf`），证明该依赖在 Arduino framework 下不会进入构建。
- 强制 `lib_compat_mode = off` 让它编译后，构建在
  `conversions/include/img_converters.h:25` 因缺 `jpeg_decoder.h` 失败：该头由
  `esp_jpeg` 组件提供，而 `v2.2.0` 的 `idf_component.yml` 要求
  `idf >= 5.1` + `esp_jpeg ^1.3.1`。本平台是 IDF 4.4.4，版本上也不在支持范围。

因此实际能改变被链接 `cam_hal.o` 的仍是仓库 README 里那条路：用
`lib/libesp32-camera.a`（4 KB、含 2.1.1 修复）替换 framework 预编译归档，或换到
自带修复归档的 core；`lib_deps` 的版本号/GitHub 直连都不能覆盖 SDK 归档。

## 关键证据

- `evidence/platformio-registry-esp32-camera.json`：registry 版本列表
  `2.0.4 / 2.0.0 / 1.0.0`。
- `evidence/esp32-camera-v2.2.0-library-fields.json`：v2.2.0 的
  `version=2.0.0`、`frameworks=espidf`。
- `evidence/pio-ldf-framework-incompatible.txt`：最小工程 LDF
  `Framework incompatible library`。
- `evidence/m5cores3-firmware-map-cam-hal.txt`：真实仓库重建后 map 中的
  `cam_hal.c.obj` 仍指向 framework 归档。
- `evidence/m5cores3-ldf-framework-incompatible.txt`：真实仓库构建的
  LDF 兼容库统计。
- `evidence/compat-off-build-jpeg-decoder-failure.txt`：强制编译后的
  `jpeg_decoder.h` 缺失。
- `evidence/esp32-camera-v2.2.0-idf_component.yml`、`...v2.1.1-...`：组件依赖
  `idf >= 5.1` / `esp_jpeg ^1.3.1`（2.1.1 为 `^1.3.0`）。

## 文件

- `report.md` — 完整分析、命令与证据边界
- `run.json` — 结构化记录
- `evidence/` — registry 响应、map 片段、LDF 与编译错误、最小工程配置

## 未覆盖项

- 物理 CoreS3 上 2 KB 归档的崩溃复现：`NOT RUN`（本机无设备）。
- 虚拟设备运行时复验：本轮是构建/链接问题，未再跑 esp32sim；上一轮
  `cores3` 启动与 CameraApp 入口结论仍然有效。
- `lib_compat_mode = off` 再手工补 `esp_jpeg` 后能否在 IDF 4.4.4 上编译通过：
  `NOT RUN`，已超出该 issue 的最小修复范围。
- 若 espressif 未来把 2.x 发布到 registry，Arduino 下仍会因
  `frameworks: espidf` 被 LDF 排除；该组合未实测，属推断。
