# esp32sim + Device Service 第三次独立复核：UIFlow2 云端出站与执行区撤权

- 日期：`2026-12-10`
- 结果：`PASS`（virtual-device validation；两项既有行为记为 NOT VERIFIED，不阻塞）
- 工作类型：`pr_review`
- 问题来源：[esp32sim #55](https://github.com/m5agent/esp32sim/pull/55) · [m5stack-esp-emulator #449](https://github.com/m5agent/m5stack-esp-emulator/pull/449)
- 源码版本：esp32sim `m5/main` @ `c0c305c5e49be0c9373cfb7cb7ca08bc4396a620`（复核头 `d7386ba85d896c530141dc5c8c97a34bfe9ef07f`），平台 `main` @ `241cb863339f0b4d42d83ce81bcd3ddaa21db4f4`（复核头 `d17c124efa8a6f159c094bd06e5c5d1740982a70`）
- 环境：macOS arm64 单机；原生 Device Service `runtime=esp32sim`，自有端口 19178/19179/19181/19182 与独立状态目录；虚拟设备，物理硬件 NOT RUN

## 结论

前一次独立复核停在“经典 ESP32 与 C3 的映射加载器写入未通知执
行区监视”这一发现上。本次复核补上该通知并为两片各加回归，重跑 fork 门禁与平台
全量套件，在并入后的运行时上重测九个默认会话：CoreS3、NanoC6、Core2 官方
UIFlow2 v2.5.5 均获得默认云授权并连通真实 broker；执行区写入立即撤权、复位后
保持；VFS 写入跨复位保持授权；篡改镜像与 Arduino 固件被拒；`network: null`
关闭。发现的两个异常（Core2 来宾写 Flash 时镜像自身 `abort()`、NanoC6 复位后
不重新关联虚拟 AP）都在撤权前的运行时上复现，属既有行为，已分别记为既有镜像
行为和 `RUNTIME-12` 模型缺口。两个 PR 均已合并并打标签。

## 关键证据

- 构建或运行：fork `cargo test --release --workspace -- --include-ignored --skip external_` 2,321 passed / 0 failed，`cargo clippy` native 与 wasm32 均通过（`-D warnings`），GitHub `test` 检查通过。
- 产物或部署：运行时合并提交 `c0c305c5`，二进制 SHA-256 `03c5752dc7a3162236b69f385e1b8873e58ee48674f80473223a8bcddb4becba`，服务补丁 `61b52cbb…`；标签 `m5-milestone-uiflow-cloud-egress-20261210`。
- 实机或服务执行：九个隔离会话（见 `run.json` 与 `evidence/final.jsonl`）。CoreS3/NanoC6 写空闲应用槽后 `revoked: executable_flash_modified`，已放行 MQTT 流收到 `ECONNRESET`，复位后仍 `revoked`；CoreS3 复位后的新连接被拒。
- 日志、测量或协议：匿名 MQTT CONNECT 均收到 broker `20020005`；串口标记与证据 ZIP 哈希见 `evidence/final.jsonl`、`evidence/ota_*.zip`。
- 平台侧：2,674 tests OK（11 skipped，Node 20.20.2）、Node 契约通过、coverage/catalog/profile/snapshot 校验通过、`git diff --check` 与 `check_pr_scope` 通过、CI 全绿后合并。

## 文件

- `report.md`：完整报告（发现、修复、复测、判定）。
- `run.json`：结构化记录。
- `evidence/`：九个会话的 JSON 行、两片执行区写入会话的证据 ZIP、fork 门禁日志。

## 未覆盖项

- MQTT 认证、配对、云端触发的来宾程序、交互式 WebREPL：NOT RUN。
- 浏览器-WASM 来宾执行、物理硬件、RF/功耗/光学/机械属性：NOT RUN。
- Core2 来宾级执行区写入撤权：官方镜像在写调用内 `abort()`，撤权前运行时同样复现，NOT VERIFIED；经典 ESP32 的写路由由运行时单元回归覆盖。
- NanoC6 复位后的来宾侧探针：复位后不重新关联虚拟 AP（`RUNTIME-12`），NOT VERIFIED。
- Tab5 侧车动态撤权回归、其他非登记板型：NOT RUN。
