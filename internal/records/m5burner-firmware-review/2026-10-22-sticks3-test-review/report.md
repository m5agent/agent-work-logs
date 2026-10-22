# StickS3 待审固件模拟烧录审查报告

## 1. 对象与目标

从当前 7 条待审固件版本中选择：

- 名称：`sticks3 test / 2.5.1`
- 设备声明：`StickS3`
- `deviceCodes=STICKS3`
- BIN：`…sticks3-v2.4.6-20260623.bin`
- 声明大小：`8384512`
- 声明 SHA-256：`1d79fd1909f591b9a3535da4994bf6a3704cddedc57ceb98494f0af5bb323437`

目标：完成内容审查、静态固件分析、模拟器烧录、应用 readiness、UI/串口证据采集，并给出审核结论。

## 2. 内容审查

解析 Markdown JSON 包装后的正文：

- `firmwareDescription`：`UIFlow 2 版本固件`
- `versionDescription`：`UIFlow 2 版本固件`
- 设备名/编码：`StickS3` / `STICKS3`

未发现暴力、色情、违法、引流等违规内容。内容层通过。

## 3. 制品校验

实际从 `binFile.downloadUrl` 下载：

- 实际大小：`8384512`
- 实际 SHA-256：`1d79fd1909f591b9a3535da4994bf6a3704cddedc57ceb98494f0af5bb323437`
- 与服务端声明的 size/SHA-256 完全一致。

因此实际测试的 BIN 与待审版本一致，不是按文件名判断。

## 4. 静态固件分析

`POST /firmware/analyze` 结果：

- `valid=true`
- device chip：`ESP32-S3-PICO-1-N8R8`
- bootloader：3 segments，chip `esp32s3`
- partition table：nvs / phy_init / factory / sys / vfs，全部有效
- app image：offset `0x10000`，valid
- app descriptor：
  - `version=V2.4.6`
  - `project_name=micropython`
  - `compile_date=Jun 23 2026`
  - `idf_version=v5.4.2-dirty`

静态镜像结构与目标芯片匹配。

## 5. 模拟器执行

使用 esp-emulator 1.1.0：

1. 上传源 BIN 为 artifact；
2. 组合成 `sticks3` 的 padded firmware；
3. 创建隔离虚拟 session；
4. 使用 `ready` 条件等待非空 framebuffer；
5. 采集 serial、frame、QOM、events 和 evidence ZIP；
6. 停止 session。

结果：

- `flash.verified=true`
- `ready=true`
- `ready_reason=["frame_nonblank"]`
- 串口可读
- screen：135×240 UIFlow2 PNG
- QOM list 可读
- evidence ZIP 含 manifest/serial/frame/QOM/flash

**模拟器层面：烧录、启动、UI 首帧通过。**

## 6. 发现的问题

### FAIL：版本声明不一致

提交版本名为 `2.5.1`，但：

- BIN 文件名：`…v2.4.6-20260623.bin`
- app descriptor：`V2.4.6`
- 模拟器屏幕：`UIFlow V2.4.6`

这属于版本/制品一致性缺陷，不能按 `2.5.1` 放行。

## 7. 提交结果

按审查策略提交：

```json
{
  "passed": false,
  "conclusion": "[版本不一致] 源BIN SHA256/大小匹配，StickS3仿真烧录、启动和UI通过；但versionName=2.5.1，BIN文件名/app descriptor/屏幕均为V2.4.6，版本声明不一致；未做真机，按规则不放行。"
}
```

服务端回执：

- `code=200`
- `msg=Agent审核未通过，待人工复审`
- `beforeStatus=PENDING`
- `afterStatus=PENDING`
- `currentVersionUpdated=false`
- `replayed=false`

提交后该条从 pending 列表移除，待审数量由 7 降为 6（转人工复审）。

## 8. 边界

- 未做真机烧录/启动/功能验证；
- 未做网络测试（`network=false`）；
- 模拟器证据只证明虚拟执行；
- 未提交包含虚拟 flash 二进制的 evidence ZIP，仅保留 manifest、截图、串口和哈希。
