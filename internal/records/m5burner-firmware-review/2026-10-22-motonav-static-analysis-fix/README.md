# MotoNav 静态分析与 StopWatch 启动失败诊断

- 日期：`2026-10-22`
- 结果：`PARTIAL`（服务修复已验证；固件未通过模拟启动）
- 工作类型：`service_debug`
- 对象：`MotoNav / v7.12.3`，StopWatch
- 服务：本机常驻固件审查服务
- 代码修复：`85e3d1e`

## 结论

第一次失败不是 BIN 损坏或 SHA 不匹配，而是静态分析器把 OTA 的**空 app1 槽**（全 `0xff`）当成致命错误：

```text
invalid image magic 0xff, expected 0xe9
```

该镜像实际包含：

- 有效 bootloader；
- 有效分区表；
- 有效 app0；
- 空 app1（OTA 备用槽）。

服务已修复为：当 bootloader、分区表和至少一个 app image 有效，且其他 app 槽为空 `0xff` 时，
判定 `effective_valid=true`，继续进入模拟器。

修复后再次执行，模拟器能烧录并启动到应用，但串口出现：

```text
nvs_open failed: NOT_FOUND
assert failed ...
Core dump ...
Rebooting...
```

同一 StopWatch profile 的 reference 固件可正常启动并出帧，因此这不是 StopWatch 模拟器整体不可用。
服务已把这类情况标记为 `E_SIM_APP_CRASH` / `manual_review`，而不是笼统的“无首帧”或 `E_INTERNAL`。

## 证据

- `evidence/firmware-analysis.json`：原始静态分析结果
- `evidence/effective-analysis.json`：服务修复后的有效判定
- `evidence/serial.log`：NVS/assert/reboot 串口日志
- `evidence/frame.png`：崩溃时 framebuffer
- `evidence/simulator-events.json`：esp-emulator 生命周期事件
- `evidence/summary.json`：结构化摘要

## 边界

- 未提交/发布 Burner；
- 未做真机验证；
- NVS 缺失可能是固件未初始化 NVS、工厂数据缺失或 StopWatch 模型初始化差异，需要固件作者/人工复核。
