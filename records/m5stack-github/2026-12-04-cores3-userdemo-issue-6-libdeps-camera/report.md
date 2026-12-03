# CoreS3-UserDemo #6 后续：lib_deps 指向 esp32-camera 2.2.0 的链接结果

## 背景

`m5stack/CoreS3-UserDemo#6` 报告进入 CameraApp 时间歇性出现
`Stack canary watchpoint triggered (cam_task)`。上一轮已确认根因是
Arduino-ESP32 2.0.7 预编译 `libesp32-camera.a` 中 `cam_task` 只有 2 KB 栈，
且 `cam_hal.c:195` 的 `ESP_LOGE("FB-SIZE")` 走格式化日志路径超出栈。

作者随后补充：PlatformIO registry 里 `esp32-camera` 最高只有 `v2.0.4`，
`^2.0.0` 因此解析到 2.0.4；他建议要么推动 registry 收录新版本，要么在
`lib_deps` 里直接写 GitHub URL：

```ini
lib_deps =
    https://github.com/espressif/esp32-camera.git#v2.2.0
```

本轮只回答这一条：这两种做法能否让固件真正链接到新版 `cam_hal.o`。

## 环境与命令

- 主机：macOS（无物理 CoreS3）
- 工具链：PlatformIO Core 6.2.0；`platform = espressif32@6.1.0`
  （Arduino-ESP32 2.0.7，ESP-IDF 4.4.4），
  `toolchain-xtensa-esp32s3` 8.4.0
- 真实仓库：`m5stack/CoreS3-UserDemo@b429684`，把 `platformio.ini` 的
  `espressif/esp32-camera@^2.0.0` 改为上述 git URL，执行
  `pio run -e M5CoreS3`。
- 最小复现工程：`evidence/platformio-minimal-test.ini`，同一 platform/board/
  framework，三个环境分别为不带 camera 依赖、registry `^2.0.0`、git `#v2.2.0`；
  另加一个 `lib_compat_mode = off` 的强制环境。

## 结果

### 1. registry 版本

`https://api.registry.platformio.org/v3/packages/espressif/library/esp32-camera`
返回的版本只有 `2.0.4`、`2.0.0`、`1.0.0`，作者观察属实。

但 package 的 owner 是 `espressif`，且上游 `v2.2.0` tag 的 `library.json` 仍写
`"version": "2.0.0"`——registry 条目由包所有者发布，PlatformIO 维护者无法替
espressif 补版本。即使补了，`"frameworks": "espidf"` 也会让它在 Arduino 工程里
被 LDF 排除。

### 2. git URL 在真实仓库中的效果

构建成功（Flash 92.6%，RAM 31.3%），依赖也装上了：

```
esp32-camera @ 2.0.0+sha.f525707 (required: git+https://github.com/espressif/esp32-camera.git#v2.2.0)
```

但：

- `.pio/build/M5CoreS3/lib*` 下没有 camera 目标文件/归档（19 个 lib 目录里没有
  esp32-camera）。
- `firmware.map` 第 987 行：

```
~/.platformio/packages/framework-arduinoespressif32/tools/sdk/esp32s3/lib/libesp32-camera.a(cam_hal.c.obj)
```

即 `cam_hal.o` 仍来自 framework 预编译归档（sha256
`f05ec6d6...`，与上一轮相同，2 KB 栈），不是下载的 v2.2.0 源码。

### 3. 为什么没被编译

同一 platform/board/framework 的最小工程打印：

```
Processing gitv220 (lib_deps: https://github.com/espressif/esp32-camera.git#v2.2.0; ...)
Framework incompatible library .../.pio/libdeps/gitv220/esp32-camera
```

原因在 `library.json`：`"frameworks": "espidf"`，没有 `arduino`。PlatformIO 的
LDF 因此把该依赖判为不兼容，既不编译也不链接；`lib_deps` 只影响“下载了什么”，
不影响“链接了什么”。

### 4. 强制编译也不行

加 `lib_compat_mode = off` 后 PlatformIO 开始编译源码，但立即失败：

```
.pio/libdeps/gitv220compat/esp32-camera/conversions/include/img_converters.h:25:10:
fatal error: jpeg_decoder.h: No such file or directory
```

`jpeg_decoder.h` 来自 `esp_jpeg` 组件。`v2.2.0` 的 `idf_component.yml` 声明
`idf: ">=5.1"` 和 `esp_jpeg: ^1.3.1`；本平台是 IDF 4.4.4，且 PlatformIO 的
library 构建不会去取 `idf_component.yml` 里的组件依赖。最早的修复版本
`v2.1.1` 也依赖 `esp_jpeg ^1.3.0`，同样不会被 PlatformIO 自动解析。

## 结论与建议

- registry 列表过期属实，但补列表既不是 PlatformIO 维护者的职责，也解决不了
  Arduino 下 `frameworks: espidf` 被排除的问题。
- GitHub 直连会让 v2.2.0 出现在 `.pio/libdeps`，但不会进入链接；
  `firmware.map` 仍是 framework 的 2 KB `cam_hal.o`。
- 能改变被链接对象的仍是仓库 README 的归档替换（`lib/libesp32-camera.a`，
  4 KB），或换到自带修复归档的 core。若要仓库内可复现，可在
  `extra_scripts` 里做构建前归档替换，而不是依赖 `lib_deps` 版本号。
- 顺带一提：现有 `espressif/esp32-camera@^2.0.0` 这行在这个平台上实际是空转
  （下载 2.0.4 但不编译），保留会让读者误以为版本可控。

## 证据边界

- 结论等级：`code-level verification`（构建、LDF 输出、link map、上游清单）。
- 未做运行时复验：本轮问题是构建/链接行为；上一轮 `cores3`/esp32sim 启动与
  CameraApp 入口验证仍然有效，但不能外推到 2 KB 归档崩溃。
- 物理 CoreS3 复现：`NOT RUN`。
- 强制编译路线若补齐 `esp_jpeg` 能否通过：`NOT RUN`。

## 复现命令

```bash
# 最小工程（三个环境）
cd <minimal-project>
pio run -e framework_only -e registry -e gitv220

# 实际仓库
git clone https://github.com/m5stack/CoreS3-UserDemo
# 将 lib_deps 的 espressif/esp32-camera@^2.0.0 换为 git URL 后
pio run -e M5CoreS3
grep -n "cam_hal.c.obj" .pio/build/M5CoreS3/firmware.map
```
