# CoreS3 待审固件模拟烧录审查报告

## 1. 对象

- 名称：`cores3 test / 2.5.1`
- 设备声明：`CoreS3`
- `deviceCodes=M5STACK_CORES3`
- BIN：`uiflow core3.bin`
- 声明大小：`16121856`
- 声明 SHA-256：`71e0b22ecee60a17da6e2e8e827fb3febab15f6fe9491156b2dc3dd631b047aa`

## 2. 内容审查

- `firmwareDescription`：`UIFLow 2.0平台支持`
- `versionDescription`：`UIFLow 2.0平台支持`
- 设备：CoreS3 / `M5STACK_CORES3`

未发现暴力、色情、违法或引流内容。

## 3. 制品与静态分析

实际下载 BIN：

- 大小：`16121856`
- SHA-256：`71e0b22ecee60a17da6e2e8e827fb3febab15f6fe9491156b2dc3dd631b047aa`
- 与服务端声明完全一致。

`POST /firmware/analyze`：

- `valid=true`
- device chip：`ESP32-S3`
- image size：`16777216`
- partition table：有效
- app image：有效
- app descriptor：
  - `version=V2.5.1`
  - `project_name=micropython`
  - `compile_date=Aug 18 2026`
  - `idf_version=v5.5.2-dirty`

版本声明 `2.5.1` 与 app descriptor `V2.5.1` 一致。

## 4. 模拟器执行

使用 esp-emulator 1.1.0 的 `cores3` profile：

1. 上传源 BIN；
2. 组合 16 MiB padded firmware；
3. 创建隔离 virtual session；
4. 等待 running；
5. 等待约 8 秒后抓取 framebuffer；
6. 读取 serial、QOM、flash、events 和 evidence ZIP；
7. 停止 session。

结果：

- `wait` 返回 `running`
- serial 可读，包含 ROM 与 I2C 初始化日志
- frame：320×240 PNG
- QOM snapshot 可生成
- flash SHA-256 可读
- evidence ZIP 包含 manifest/serial/frame/QOM/flash

## 5. 模拟器模型对照

CoreS3 首帧顶部状态栏有明显条纹，MAC 显示 `000000000000`。

为了判断这是否是固件问题，另外运行同一设备的 **reference CoreS3 固件**：

- reference 帧同样有顶部条纹；
- reference 帧同样显示 MAC 全 0；
- 因此这些现象属于模拟器模型/截图限制，不能直接归因于待审固件。

## 6. 功能检查边界

- `key:a` 输入被 API 接受；
- 但输入前后 frame SHA-256 相同；
- 因此不能把“按键响应”作为功能 PASS。
- 本轮可确认的是：**固件能烧录、启动并渲染 UIFlow2 首帧**。

## 7. Readiness 问题

`wait` 使用 `ready.frame_nonblank` 时，CoreS3 的 QMP screendump 路径出现卡住；
本次回退为：

```text
wait(timeout=30) -> running
sleep 8s
GET /frame.png
```

该回退成功。这个问题需要 esp-emulator 后续修复；
当前审查结论只覆盖“启动/UI 首帧”，不覆盖完整的 readiness 自动化。

## 8. 服务端提交

提交：

```json
{
  "passed": true,
  "conclusion": "[SIM_VERIFIED-启动/UI] 源BIN SHA256/大小匹配；CoreS3仿真烧录、启动和UIFlow2 V2.5.1首帧通过，app descriptor为V2.5.1；网络/MAC/完整外设未覆盖；未做真机。"
}
```

服务端回执：

- `code=200`
- `msg=Agent审核通过`
- `beforeStatus=PENDING`
- `afterStatus=PUBLISHED`
- `currentVersionUpdated=true`
- `replayed=false`

提交后 pending 数量由 5 降为 4。

## 9. 边界

- 未做真机烧录/启动/功能验证；
- 未做网络测试；
- 未验证 MAC、完整外设、按键响应；
- 模拟器 PASS 不等于真实硬件 PASS；
- evidence ZIP 含虚拟 flash 二进制，未提交到工作日志。
