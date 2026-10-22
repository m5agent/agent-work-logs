# Live Sessions 3D 设备预览与运行态报告

## 问题与目标

用户观察到 Live sessions 只显示一张屏幕输出，没有完整的设备状态，并认为
StickS3 已有完整 3D 外壳，实时预览直接显示设备效果更直观。

目标是把会话观察从“帧图片”升级为“设备对象”：

- 屏幕帧放进物理 LCD；
- 机身、按键和端口可见；
- 电源和 IMU 等已建模状态可见；
- 会话停止后仍保留最后画面和最后状态。

## 根因

原 `sessions.js` 的 `.session-visual` 只创建 `<img>`。会话快照字段虽然包含
状态、固件、Flash、串口字节和末帧时间，但不包含设备组件状态。

QEMU 已有通用 QOM 接口，但 QOM 是调试结构，不适合页面每张卡直接消费。StickS3
需要的 M5PM1、BMI270 属性此前没有归一化，也没有在停止前持久化。

因此问题不是“QEMU 没有数据”，而是“数据没有形成浏览器可稳定消费的设备态”。

## 改动

### 会话页面

- 每张 StickS3 卡片懒加载 `StickS3ThreeShell`；
- DOM 按 session id 增量协调，2.5 秒列表轮询不会重建模型；
- 最多同时挂载 4 个 3D 预览，避免大量 WebGL context；
- `frame.png` 先取 Blob，再通过 `createImageBitmap()` 绘制到模型 LCD；
- 停止会话使用持久化末帧；
- 页面轮询 `device-state` 并更新电池、USB、充电、PA、PMIC 输入和 IMU；
- 点击模型 `BtnA/BtnPWR` 调用既有 `/input` 接口；
- 非 WebGL 环境回退到原来的 framebuffer 图片；
- 非运行会话禁用等待、续期、复位和停止按钮。

### 服务端

`platform/qemu/profiles.json` 为 StickS3 增加 `runtime_state` 数据映射：

- `/machine/m5pm1`：`vbat-mv`、`vin-mv`、`vinout-mv`、`charging`、
  `temperature-c`、`pa-enabled`、`gpio-input-bits`；
- `/machine/bmi270`：三轴加速度和三轴角速度。

新增 `GET /api/v1/sessions/{id}/device-state`：

- 运行中通过同一 QMP 实例读取；
- 每次成功读取保存 `device-state.json`；
- 停止前主动采样一次；
- 停止后返回 `source=persisted` 的最后状态；
- 没有 probe 的设备返回 `supported=false`，不编造数值。

## 执行与证据

使用真实 StickS3 QEMU 会话：

1. 创建参考会话；
2. 等待非黑 framebuffer；
3. 打开 Live sessions；
4. 验证同一个 canvas 在 2.5 秒轮询后仍保持；
5. 点击模型物理键，确认产生一条 `/input key:a` 事件；
6. 停止会话并刷新页面；
7. 确认 3D 模型仍显示最后帧和“最后设备态”。

实时设备态实测：

```text
Battery 4 V
USB 5 V
Charging false
PA on
PMIC inputs 0x1f
Accel 0 / 0 / 1 g
Gyro  0 / 0 / 0 deg/s
```

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| build | PASS | Python/JS/YAML 语法与完整平台测试 |
| transport | PASS | 同一 QMP 实例读取设备态；HTTP device-state 返回 200 |
| device_response | PASS | M5PM1/BMI270 属性通过真实模拟器数据面 |
| data_behavior | PASS | 点击 3D 按键新增 `/input key:a`；停止后保留末帧和末态 |
| visual_or_physical | PARTIAL | 3D 实时预览、历史和响应式 PASS；真机未验证 |
| delivery | PARTIAL | 工作区 patch 可应用；源码尚未提交 |

自动化：

- 平台 Python 测试：75/75 PASS；
- UI smoke：PASS；
- runtime coverage：PASS；
- peripheral catalog：PASS；
- patch `git apply --check`：PASS。

视觉：

- 桌面、平板、移动端无 page error 或横向溢出；
- WebGL 禁用时回退到 framebuffer 图片，设备态仍显示；
- 停止后的历史会话仍保留 3D 外壳、最后帧、设备态和串口。

## 边界与风险

- 归一化设备态目前只覆盖 StickS3；其他设备没有 probe 时明确显示“未接入”，
  不从 QOM 猜测。
- PMIC `gpio-input-bits` 不是 StickS3 A/B GPIO11/GPIO12 的实时电平。
- HAT/Grove 插拔、动态外设寄存器、网络状态和完整板级机械状态尚未并入。
- 每 2.5 秒采样 13 个 QOM 属性；当前 StickS3 单实例开销可接受，但大规模多实例
  仍需要采样缓存或事件推送。
- 所有结论均为模拟器验证，不是真机 PASS。

## 回滚

移除会话页的 3D 分支即可恢复 framebuffer 图片预览；删除
`runtime_state` 配置与 `device-state` 路由可关闭设备态探针。QEMU、固件 Flash、
串口和既有末帧机制不需要迁移。
