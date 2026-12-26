# 空 Port A 的探测为什么会成功

## 原应用

- [Missing Lover 2009 v1.0.0](https://burner.m5stack.com/firmware/2135761616530739201/) 在 CoreS3 上先报告 `FACES=0`，之后空 Port A 被识别成 `FACES 0x08 detected`。旧版原生服务约 52.1 秒客体时间内复位 9 次。另用 b41360ac 的 CLI 复测，12 秒内出现两次相同的 `StoreProhibited`。应用描述符标记为 v5.5.4-dirty，未提供匹配的 ELF。
- [Breezy Island Holiday v4.1.0](https://burner.m5stack.com/firmware/2134266685429551105/) 在 Tab5 上原版服务约 28.4 秒客体时间内复位 3 次，首段串口同时有 JPEG 超时与 `Store access fault`。[esp32sim #78](https://github.com/m5agent/esp32sim/pull/78) 解决 JPEG 解码；[此前同图复测](https://github.com/m5agent/agent-work-logs/blob/8fe6865ce02067ba24c2e10f30ef769e3af5a5d4/records/m5stack-esp-emulator/2026-12-23-tab5-jpeg-decoder/review-fixes.md) 已在解码完成、显示正常之后单独复现 I²C 故障。

## 可复现的对照

[设备服务摘要](evidence/native-summary.json) 的原应用使用 `3266dad3a5a506ff530ff2752d913a9bff5560ca` 和公开服务补丁。原版合并镜像从偏移 0 开始，末尾以 0xFF 补至 16 MiB。用独立 Device Service 的 `/api/v1` 上传 artifact，导入固件，创建 `runtime=esp32sim` 的 cores3 或 tab5 会话，不挂接 Unit。运行约 66 秒墙钟时间后读取复位计数、控制台、屏幕及 QOM。串口摘要最多取前 65536 字节，复位次数取运行时计数。每次取证 ZIP 校验后以 `purge=0` 停止。证据只保留哈希和选定标记，省略原始串口与环境标识。

[最小工程](code/i2c-probe/README.md) 使用 v5.5.5 构建环境，在工程副本中替换为 v5.5.4 的 `i2c_master.c`，再只应用 [Espressif 5.5 分支修复](https://github.com/espressif/esp-idf/commit/1d76676c781a3c26e8bbc5949f946dc9d3cd35a4)。Core 0 分配 I²C0 中断，Core 1 发起探测。NACK 后自动 STOP 的完成中断可能残留，在下一次探测开中断时被当作本次完成。修复在重新使能时清除旧状态。没有修改模拟器调度、总线应答或应用判断。

两次独立构建，三种配置、两个驱动版本、两种接线，共 24 次 CLI 运行。表中次数为一次 100 次查询的结果，两轮一致。另在原版服务用最小固件复核空地址，CoreS3 为 50→0 次，Tab5 加载版为 36→0 次。不同运行时和调度下旧驱动误报次数有变化，不能据此推断硬件发生率。无负载 Tab5 对照没有复现。物理设备、实际 FACES 底座、浏览器和应用重建均为 **NOT RUN**。

## 应用作者的修复和验收

[上游 #19204](https://github.com/espressif/esp-idf/issues/19204) 已由 [PR #19205](https://github.com/espressif/esp-idf/pull/19205) 处理。将项目更新到包含修复的 [ESP-IDF v5.5.7](https://github.com/espressif/esp-idf/blob/v5.5.7/components/esp_driver_i2c/i2c_master.c)，或在兼容的 5.5 分支应用上述回移，检查本地驱动改动并清理构建目录后重新编译。保留旧 SDK 和原镜像以便回退。请提供新合并 BIN、对应 ELF 与 SDK 提交。

原机型同一接线至少运行 60 秒客体时间。CoreS3 空口应持续保持 FACES=0，Tab5 应完成多次 JPEG 场景解码。两者都需无异常、无复位，再接入已知设备确认阳性路径。两款应用的公开页面尚未列出可提交代码的源码仓库。本记录只验证了驱动修复，原应用仍待复测。
