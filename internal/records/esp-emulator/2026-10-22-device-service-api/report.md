# 虚拟设备租用服务 API 报告

## 背景

用户要求先不实现网络和 Tab5，把模拟平台组织成其他 Agent 可以直接使用的设备
服务：按需创建虚拟设备、烧录指定固件、读取串口/画面、注入输入并最终销毁。

## 实现

### 设备范围

服务从现有 `tests/uiflow2/device_matrix.json` 和 QEMU profiles 生成设备目录。

- 可创建：12 台 QEMU-backed ESP32；
- 明确禁用：Tab5、CardputerZero；
- 网络能力字段固定为 `false`；
- 每台设备返回 flash、display、serial、screenshot、input、QOM 能力。

### 固件输入

1. `POST /api/v1/artifacts` 上传二进制 artifact，按 SHA-256 内容寻址；
2. `POST /api/v1/firmware` 生成 flash-sized 镜像：
   - `merged`：完整 merged image；
   - `segmented`：带 offset 的 bootloader/partition/app/filesystem 分段；
   - 拒绝越界、重叠、空 artifact；
3. `POST /api/v1/sessions` 接受 reference firmware 或指定 `firmware_id`。

### Session 生命周期

```text
provisioning -> flashing -> booting -> running
                                  \-> failed
running -> stopping -> stopped
```

- global `max_sessions` 和 per-device `max_per_device`；
- 每个 session 独占一个 QEMU 进程；
- 首次准备虚拟 Flash 使用真实 esptool；
- prepared flash 缓存不可直接交给 guest 使用；
- 每个 session 复制独立 `virtual-flash.bin`；
- lease 到期由 janitor 停止；
- stop/failed session 可查询，`purge=1` 删除 session 文件。

### HTTP API

实现 18 个 OpenAPI path：

- device catalog / capacity / firmware / artifacts；
- session create/list/status/wait；
- serial/log/frame；
- input/QOM/reset/renew/stop/delete。

文档：

- `docs/device-service-api.md`
- `docs/device-service.openapi.yaml`
- `GET /api/v1/openapi.yaml`

## 集成验证

### StickS3

- reference firmware；
- `esp-emu-esptool`；
- 8 MiB virtual flash；
- session 进入 running；
- serial 读到 ESP32-S3 ROM；
- PNG 为 135×240 非黑 UIFlow2 界面；
- `key:a` 输入返回 accepted。

### NanoC6

- C6 后端；
- 4 MiB virtual flash；
- esptool 校验通过；
- serial 读到 ESP32-C6 ROM 和 flash boot；
- 官方 reference image 没有矩阵测试 VFS 的 `NANOC6_BOOT_FLAG`，所以应用级串口
  marker 为 `NOT RUN`。

### Core2

- QEMU ESP32 ROM esptool；
- 16 MiB virtual flash；
- serial 读到 UIFlow2 V2.5.3 banner；
- framebuffer 返回 320×240，但采样时仍为黑屏；
- 因此只确认烧录/启动，不确认视觉就绪。

### 上传固件

上传 StickS3 的真实 merged image，服务生成 flash-sized firmware，再创建 session；
等待后得到 135×240 非黑 UIFlow2 UI。证明通用 artifact 路径可用。

### Tab5 启用

后续按用户要求把 Tab5 从禁用改为可创建，但不把外设不完整隐藏：

- session 返回 `peripheral_status=partial` 和完整 blocker 列表；
- P4 参考镜像通过真实 esptool 分块写入 16 MiB 虚拟 Flash；
- C6 ESP-Hosted 协处理器启动；
- P4 串口到达 `TAB5_UI_DRAWN 1280 720`；
- GDB framebuffer 返回 1280×720 PNG；
- 触摸逻辑坐标 640,520 转换为 raw 199,640，串口出现
  `TAB5_TOUCH` 和 `TAB5_DRAW_AFTER_TOUCH`；
- camera/audio/USB/SDIO/dynamic I2C 仍为 PARTIAL。

### Web 观察页

新增 `/platform/web/sessions.html`：

- 展示服务容量和会话列表；
- 每 2.5 秒刷新会话状态和串口；
- 对运行中的有屏设备刷新 framebuffer；
- 支持创建、续期、复位、等待和停止；
- 支持 Authorization 凭据认证。

浏览器实际验证：页面显示 13 个可创建设备、创建 StickS3、看到实时画面和串口、
停止会话。页面自身无 JavaScript 错误。

### 端口

本机 `8080` 已被 Docker Desktop 容器 `device-test-agent-web-1` 监听。
服务默认端口改为 `8787`，启动前检查为空闲；旧端口仍可显式传入，
但会与现有 Docker Web 冲突。

## 验证结果

| 检查 | 状态 | 依据 |
| --- | --- | --- |
| Python tests | PASS | 56/56 |
| OpenAPI syntax | PASS | 3.1.0，18 paths |
| runtime coverage | PASS | 校验通过 |
| peripheral catalog | PASS | 校验通过 |
| StickS3 service session | PASS | flash + serial + frame + input |
| uploaded firmware session | PASS | artifact + firmware + frame |
| NanoC6 service session | PARTIAL | flash/boot serial PASS；应用 marker 未验证 |
| Core2 service session | PARTIAL | flash/UIFlow banner PASS；视觉未验证 |
| Tab5 service session | PASS | 16 MiB flash + UIFlow UI + 1280×720 frame + touch；外设 PARTIAL |
| sessions dashboard | PASS | 浏览器创建 StickS3、实时画面/串口、停止 |
| warm pool | NOT RUN | 当前为按需冷启动 + flash cache |
| full matrix | NOT RUN | 本轮不跑全量 |
| real hardware | NOT RUN | 无真机 |

## 验证边界

- `running` 是 QEMU/QMP 进程状态，不是应用 ready；
- 应用级验证必须使用 serial marker、输入后画面或截图；
- reference 官方镜像不包含测试 VFS 的 marker；
- Core2 仍有已知 cache panic 风险；
- API 是本地可信服务，不应直接暴露到公网；
- 不包含网络与 Tab5。

## 风险与回滚

- 风险：任意 QOM 是可信本地控制面，不应开放给不可信租户；
- 风险：session 不持久化，服务重启后 lease 丢失；
- 风险：当前 warm pool 不提供，首次烧录可能等待数十秒；
- 回滚：撤销源码提交 `7ee2726` 可恢复静态目录/旧 API；已生成的 cache 位于
  `.cache/service`，可单独删除。
