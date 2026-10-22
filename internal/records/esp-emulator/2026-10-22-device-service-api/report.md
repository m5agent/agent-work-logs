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

### 停止会话后画面丢失

用户观察到上传 UIFlow 固件烧录成功后，设备在网页上立即变为历史设备并显示
`stopped`，同时没有画面。检查最新上传固件会话的时间线后确认：

- flash 经真实虚拟 esptool 校验成功；
- 应用就绪时已获得 31530 个非黑像素、17384-byte PNG；
- 审查 Agent 读取 QOM 和 evidence bundle 后正常调用 stop/delete；
- 最终生命周期事件为 `stopped`、`purge=false`。

因此不是烧录失败、QEMU 崩溃或应用重启，而是两个展示/保留问题：

1. 服务只在运行期查询 framebuffer，停止后 `/frame.png` 返回
   `409 session_not_running`，最后一帧没有持久化；
2. 网页默认隐藏 stopped 会话，正常清理看起来像设备消失。

修复后：

- 每次成功截图写入 `last-frame.png` 和 `last-frame.json`；
- 停止运行中会话前补抓最后一帧；
- stopped 会话仍可通过 `/frame.png` 读取最后画面；
- session snapshot 返回 `last_frame_available` 和
  `last_frame_captured_at`；
- 网页显示活动会话，并保留最近 30 分钟内保存了最后一帧或串口的完成
  会话；“显示全部历史”可展开更早记录。

同一上传固件复测中，停止前后截图都是 135×240 RGB PNG，停止后
`/frame.png` 返回 HTTP 200。浏览器实际页面显示 StickS3 `running`、
UIFlow2 V2.4.6 画面和串口输出。

### 并发容量与 QMP 恢复

用户询问为什么最大设备数是 4，以及批量自动审核时能否提高并发。检查后确认：

- 4/2 是服务初始硬编码默认值和当时 screen 启动参数，不是 CPU 压测得到的上限；
- 当前宿主为 Apple M4，10 个逻辑核、32 GiB 内存；
- 6 个 StickS3 同时运行时，`ps` 生命周期平均 CPU 合计 144.4%，RSS
  合计 695.2 MiB；
- 8 个活动会话（6 StickS3 + 2 CoreS3）可以同时创建，`/capacity` 中位
  延迟约 0.37 ms；
- 6 个 StickS3 并发截图全部 HTTP 200，均为 135×240 PNG，整个批次约
  46 ms 完成；
- 扩容后重启服务，3 个 StickS3 并发运行时 CPU 合计 65.5%，RSS
  347.9 MiB，3 路并发截图约 31.6 ms 完成，`/capacity` 中位延迟约
  0.43 ms。

默认值调整为 `max_sessions=8`、`max_per_device=6`，并支持：

```text
M5_SERVICE_MAX_SESSIONS
M5_SERVICE_MAX_PER_DEVICE
```

及对应 CLI 参数覆盖。超过容量仍返回 `429` 和 `Retry-After`，持久化批量
队列尚未实现。

重启前旧服务出现 `/capacity` 3 秒超时；一个 session 的 QMP 握手超时，
另一个 QMP socket 拒绝连接。说明控制面被卡住的会话拖住，而不是 CPU
不足。修复方式：

- QMP socket 命令限制为 10 秒，超时后关闭旧连接并返回 `qmp_timeout` /
  HTTP 504；
- `list_sessions` 在全局服务锁内只复制 session 引用，实际 snapshot 在锁外
  执行，避免慢会话阻塞 `/health` 和 `/capacity`；
- 重启服务后容量和健康接口恢复正常。
- 重启后批量清理 6 个 orphan session 目录，session 目录从 88 MiB
  降至 0 B。

### 12 会话容量复测与默认值调整

后续验证确认宿主实际为 Apple M4，`Mac16,10`，4 个性能核 + 6 个能效核，
共 10 个逻辑核，32 GiB 内存。因此不能把此前记录中的 8 台默认值当成
硬件上限。

8 台 StickS3 同时运行：

- 8 个 QEMU 全部处于 running，并具备持久化末帧；
- `ps` CPU 合计 167.5%，其中 100% 表示一个完整核心；
- RSS 合计 983.1 MiB；
- 按单进程 physical footprint 和 service footprint 估算约 778 MiB；
- `top` 系统采样为 user 17.27% + sys 7.21%，idle 75.50%；
- 第 9 个请求在 0.923 ms 内返回 `429 capacity_exhausted`。

12 台 StickS3 同时运行：

- 12/12 在约 13.6 秒内达到非黑首帧；
- CPU 合计 226.9%，约等于 2.27 个主机核心（主机共 10 核）；
- RSS 合计 1457.9 MiB，physical footprint 1122 MiB；
- `top` 系统采样为 user 20.28% + sys 7.41%，idle 72.30%，1 分钟 load
  average 5.40；
- 12 路并发 `frame.png` 全部 HTTP 200，单路 18.1–39.5 ms；
- `/capacity` 为 0.835 ms，第 13 个请求在 0.872 ms 内返回 429。

据此把默认容量调整为：

```text
max_sessions=12
max_per_device=8
```

线上 8787 服务已重启验证新默认值。该结果不意味着 12 是所有设备的固定
上限；Tab5、持续高负载固件和混合设备仍需独立做容量测试。环境变量和 CLI
继续用于按部署环境扩大或收紧容量。

对应最小 patch 为 `patches/0001-capacity-12x8.patch`，base
`2f3b501`，已通过 `git apply --check`。

### 端口

本机 `8080` 已被 Docker Desktop 容器 `device-test-agent-web-1` 监听。
服务默认端口改为 `8787`，启动前检查为空闲；旧端口仍可显式传入，
但会与现有 Docker Web 冲突。

### 服务调用审查与硬化

审查发现：

- 4 个 stopped session 仍留在内存列表，网页为每个会话渲染空 frame；
- 每个 stopped session 保留 8 MiB 虚拟 Flash，共 24 MiB；
- 服务重启后旧目录没有对应内存 session，形成 orphan；
- `gpio-button` 错误继承了同 case 的 BMI270 QOM；
- `running` 没有应用级就绪门槛，证据需要审查 Agent 自己拼接。

本次修复：

- session 默认只返回活动租约，`include_stopped=1` 才显示历史；
- 页面增加“显示历史/清理历史”；
- `DELETE /sessions?state=stopped&purge=1` 同时清理内存 session 和
  重启后遗留的 orphan 目录；
- readiness 支持 serial markers、nonblank frame、最小 PNG/非黑像素和
  `require_all`；
- evidence ZIP 统一包含 manifest、时间线、串口、日志、frame、QOM 和可选 flash；
- firmware analysis 检查 ESP image、chip ID、partition table、app image 和
  app descriptor；
- QOM 支持 list、递归 snapshot、snapshot diff；
- flash 支持 hash/bin、snapshot、snapshot diff；
- 增加 session events、artifact list/delete、SKU/deviceCodes/coverage metadata；
- legacy catalog API 统一鉴权，容量错误返回 `Retry-After`；
- runtime interfaces 按 model 的 QOM 路径和能力过滤，case 完整接口放入
  `case_interfaces`。

真实验证：

- StickS3 readiness 在 31524 个非黑像素和 17389-byte PNG 时通过；
- BMI270 `accel-x` 0 → 0.5 的 QOM diff 正确识别；
- evidence ZIP 包含 manifest、serial、frame、logs 和 QOM snapshot；
- StickS3 UIFlow2 静态分析 valid=true，识别 ESP32-S3、5 个分区和
  V2.5.3/micropython app descriptor；
- 4 个 stopped session + 3 个 orphan 目录清理后，session 目录为 0 字节；
- 网页 active-only 视图显示空状态，不再出现历史黑框。

## 验证结果

| 检查 | 状态 | 依据 |
| --- | --- | --- |
| Python tests | PASS | 72/72 |
| OpenAPI syntax | PASS | 3.1.0 v1.1.0，28 paths |
| runtime coverage | PASS | 校验通过 |
| peripheral catalog | PASS | 校验通过 |
| StickS3 service session | PASS | flash + serial + frame + input |
| uploaded firmware session | PASS | artifact + firmware + frame |
| NanoC6 service session | PARTIAL | flash/boot serial PASS；应用 marker 未验证 |
| Core2 service session | PARTIAL | flash/UIFlow banner PASS；视觉未验证 |
| Tab5 service session | PASS | 16 MiB flash + UIFlow UI + 1280×720 frame + touch；外设 PARTIAL |
| sessions dashboard | PASS | 浏览器创建 StickS3、实时画面/串口、停止 |
| application readiness | PASS | StickS3 nonblank frame readiness |
| evidence bundle | PASS | hashed ZIP with manifest/serial/frame/log/QOM |
| static firmware analysis | PASS | ESP32-S3 chip, partitions, app descriptor |
| QOM/flash snapshot and diff | PASS | BMI270 QOM diff and flash snapshot APIs |
| history cleanup | PASS | stopped/orphan sessions removed, black-card UI removed |
| model interface mapping | PASS | button no longer inherits BMI270 QOM |
| last frame persistence | PASS | stopped session returns the pre-stop 135×240 frame with HTTP 200 |
| completed-session dashboard | PASS | recent stopped session remains visible with saved frame; current running StickS3 shows live UI and serial |
| capacity default and sizing | PASS | 8 global / 6 per model; measured six StickS3 at ~144.4% CPU and ~695 MiB RSS |
| eight-session capacity smoke | PASS | 8 active sessions; capacity median latency ~0.37 ms; six concurrent frames HTTP 200 |
| twelve-session capacity smoke | PASS | 12 StickS3 ready; ~226.9% CPU, 1457.9 MiB RSS, 1122 MiB footprint; 12 frames in 18-39 ms |
| capacity defaults 12x8 | PASS | default raised to 12 global / 8 per model; live service restarted and verified |
| QMP timeout isolation | PASS | QMP timeout maps to HTTP 504 and no longer holds capacity behind a stuck session |
| post-restart service health | PASS | health and capacity HTTP 200 after restart; dashboard shows 0/8 active |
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
- 回滚：撤销最后一帧持久化提交 `c3b7422` / `42c9d80` 可恢复旧行为；撤销
  本轮硬化提交 `67fbd3e` / `1c11dd8` 可恢复旧服务 API。已生成的 cache
  位于 `.cache/service`，可单独删除。
