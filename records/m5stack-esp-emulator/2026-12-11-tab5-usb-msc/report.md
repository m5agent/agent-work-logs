# Tab5 Device Service USB MSC 验证报告

## 根因和改动

P4 运行时可从 `--usb-msc-image` 读入磁盘镜像，已有 DWC2 USB Host MSC
控制器通路。Device Service 缺少镜像绑定和挂载输入，运行时私有控制协议
也未转发 `usb-msc`。本次添加会话创建参数 `usb_msc_image_artifact_id`
和 `usb-msc` 的 `attach`、`detach`。镜像上限 64 MiB，按 512 字节对齐，
运行时将其作为只读 MSC 介质。镜像在创建时冻结，更换镜像需要新会话。

Tab5 的设备本地 USB Host 模型关联这条回归。冻结后端的旧 DWC 故障分类仍
由对应后端状态决定。

## 复现和验证

按 [结构化记录](run.json) 的平台提交检出源码，使用 USB MSC 夹具目录的
README 构建探针并执行 `run_service.py`。探针以 M5Stack Arduino
`3.3.10-a` 和 `m5stack:esp32:m5stack_tab5` 构建。使用隔离 Device
Service，锁定的 ROM、ESP-Hosted 侧车和原生 esp32sim 运行时由资产锁校验。
执行时附加 `--debug usb_otg` 以保留 DWC2 日志。

MSC 会话首次挂载前无来宾枚举标记。挂载后首条 Bulk OUT 传输
`ep=2 out 31/31`，对应 `READ(10)` CBW。Bulk IN 返回
`ep=1 in 512/512` 和 `ep=1 in 13/512`，分别为数据与 CSW。
串口回读 512 字节与镜像第 4 扇区一致。拔盘后 ESP-IDF 的设备移除事件产生
`MSC_REMOVED`。证据 ZIP 取回后以 `purge=0` 停止并验证租约释放。

HID 使用 [先前的 Maker Fighter 1.4 夹具流程](https://github.com/m5agent/agent-work-logs/blob/248f1211dc6d426bda1ca2ca85687fc680cdb68c/records/m5stack-esp-emulator/2026-11-30-usb-ble-issue-fixes/report.md)。
采用 `gt911-ili9881c` 档案，等来宾报告 joystick connected 后，
先后注入 `[0,0,1]`、`[0,0,0]`、`[127,0,0]`、`[0,0,0]`、
`[0,0,2]`、`[0,0,0]`，保留来宾画面、DWC2 interrupt-IN 及停机前 ZIP。
首次 HID 请求因档案名写作 `gt911` 被 API 拒绝，来宾阶段为 `NOT RUN`。
修正为已登记的档案后独立复跑。

各次执行的输入和哈希见 [虚拟设备摘要](evidence/session-summary.json)。
此文件由原始 ZIP 派生，省略会话标识、文件路径和环境配置。
原始固件、ROM、磁盘内容和 ZIP 未纳入公开记录。

平台套件首轮有两项静态检查失败。OpenAPI 审计清单还绑定旧哈希，Tab5
用例组仍期望 7 项。补入 USB MSC 审计条目与第 8 项用例的映射后，
两份相关测试模块的 11 项通过。

## 检查结果

- Python 3.12.14 的平台 unittest 执行 `2688` 项，通过 `2677` 项，跳过 `11` 项。
- Node 22.14.0 的 `npm run --prefix platform/tests test:contracts` 通过。
- Rust 1.100.1 的 workspace release 测试通过 `2331` 项，native VQ 回归通过 `48` 项。
  native 与 WASM Clippy 在 `-D warnings` 下通过。
- Runtime coverage、peripheral catalog、profile、snapshot、OpenAPI、
  PR scope 和 diff 检查通过。

[MSC 夹具与复现命令](https://github.com/m5agent/m5stack-esp-emulator/blob/7e5cf68292476abce23d7a13e9bd053ef4470f14/tests/firmware/tab5_usb_msc/README.md)。
[运行时控制协议提交](https://github.com/m5agent/esp32sim/commit/ac8566ecc3c51f69a504a8cb6f61de583e1dfc61)。

## 边界与回滚

物理 USB、电气行为、挂载文件系统、P4 USB device 模式、浏览器来宾和
常驻部署为 `NOT RUN`。需要回滚时，将平台改动和其运行时锁一起撤回，
恢复到记录中的基线。
