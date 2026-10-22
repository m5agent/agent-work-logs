# MotoNav 静态分析与 StopWatch 启动失败报告

## 1. 现象

Web 点击 `MotoNav / v7.12.3` 后任务失败：

```text
static firmware analysis failed
status=fail, lane=FAIL
```

事件顺序：

```text
queued -> running -> content PASS -> hash PASS -> static analysis -> done FAIL
```

## 2. 第一次根因：空 OTA app1 被误判

实际 BIN：

- 大小：`1731008`
- SHA-256：`5bc809af778e654293e5de0c980884a26c147904594c0e0ea3aae1483fab2831`
- 与 Burner 声明一致

镜像结构：

- bootloader：offset `0x0`，有效；
- partition table：offset `0x8000`，有效；
- app0：offset `0x10000`，有效；
- app1：offset `0x310000`，全 `0xff`，是未使用的 OTA 槽。

分析器返回：

```json
{
  "valid": false,
  "errors": ["invalid image magic 0xff, expected 0xe9"],
  "app_images": [
    {"label": "app0", "valid": true},
    {"label": "app1", "valid": false, "errors": ["invalid image magic 0xff, expected 0xe9"]}
  ]
}
```

这是合法的 factory image，不是 BIN 损坏。服务旧逻辑把顶层 `valid=false` 当成致命失败。

## 3. 服务修复

代码提交：`85e3d1e`

新增 effective 静态判定：

- bootloader valid；
- partition table valid；
- 至少一个 app image valid；
- 其他 app image 只能是空 `0xff` 槽；
- 非空 app image 错误仍然失败。

验证结果：

```text
analyzer_valid=false
effective_valid=true
valid_app_slots=[app0]
empty_app_slots=[app1]
```

## 4. 第二次失败：应用启动崩溃

静态分析放行后，esp-emulator 创建 StopWatch session，串口出现：

```text
nvs_open failed: NOT_FOUND
assert failed: 0x42047c4f ...
Core dump ...
Rebooting...
```

模拟器 session 最终失败，QMP socket 未出现。服务现在会读取失败 session 的 serial/log/events，
并标记：

```text
status=manual_review
lane=SIM_PARTIAL
error_code=E_SIM_APP_CRASH
```

## 5. reference 对照

使用同一 StopWatch profile 跑 reference UIFlow2：

- `wait` 返回 `running`；
- serial 正常；
- framebuffer 出首帧；
- 说明 StopWatch 模拟器整体可启动。

因此当前 MotoNav 的 NVS/assert 不是单纯的 StopWatch 设备不可用。

可能原因：

1. 固件未初始化 NVS 就调用 `Preferences.begin()`；
2. 工厂镜像依赖外部 NVS/factory 数据，BIN 本身没有带；
3. StopWatch profile 的 NVS 初始化与目标固件预期不同。

目前未做真机验证，不能断言根因属于哪一类。

## 6. 当前结果

- 内容审查：PASS；
- SHA/size：PASS；
- 静态分析有效判定：PASS（修复后）；
- 模拟启动：FAIL；
- reference StopWatch：PASS；
- 最终任务：`manual_review / E_SIM_APP_CRASH`；
- 未提交 Burner，未发布固件。

## 7. 证据

- `evidence/firmware-analysis.json`
- `evidence/effective-analysis.json`
- `evidence/serial.log`
- `evidence/frame.png`
- `evidence/simulator-events.json`
- `evidence/summary.json`
