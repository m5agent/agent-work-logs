# Dragon Detector 0.14.0：内容语义与模拟器缺陷归因

- 日期：`2026-11-02`
- 结果：`PASS`（内容语义复核）／`PARTIAL`（模拟器未启动，固件 `NOT EVALUATED`）
- 工作类型：`service_debug`
- 源码版本：`dev.bot/firmware-review-service` @ `223e11d`

## 结论

“Adult Mode (18+)” 不应仅因名称直接判为色情。公开发布说明明确该功能：

- 默认关闭，需要用户主动开启；
- 只被动监听成人用品 BLE 广播；
- 不配对、不连接、不查询 GATT、不发送控制命令；
- 不包含色情媒体、性行为描写、未成年或非自愿内容。

因此内容语义可判 `PASS`，但 M5Burner 版本描述确实过于简略，建议发布者明确写出
“默认关闭的成人用品 BLE 被动检测”。

首次审查在内容 `MANUAL` 后直接结束，没有进行模拟器测试。服务已修正为：
`MANUAL` 继续静态检查和安全的虚拟设备测试，最终仍保持 `manual_review`。

重跑后模拟器暴露真实基础设施缺口：

```text
qemu-system-xtensa: unsupported machine type: "m5dial"
```

设备目录却把 Dial 标为 `creatable=true / backend_ready=true`。因此本轮固件
`NOT EVALUATED`，不能把启动失败归因给固件。

## 关键证据

- `evidence/review-summary.json`
- 源 BIN SHA-256：`e873973edd028700ce64881c89c233c02c463d217f6ee3d2d5d9f33a4fe17321`
- 静态分析：ESP32-S3FN8，`app0` 有效，`app1` 为空 OTA 槽
- AI 内容复核：`PASS`，理由见摘要
- 模拟器 stderr：`unsupported machine type: "m5dial"`
- 最终 job：`manual_review / SIM_PARTIAL / E_EMULATOR_MACHINE_UNAVAILABLE`

## 未覆盖项

- 固件启动、UI、旋钮/触摸、网络和功能行为：`NOT RUN`
- 物理 Dial：`NOT RUN`
- 恶意软件/木马检测：`NOT RUN`
- Burner 提交：`NOT RUN`
