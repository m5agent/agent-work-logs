# NanoC6 COEX R2 定时器与固定负载

- 日期 `2026-12-12`
- 结果 `PARTIAL` · virtual-device validation
- 工作类型 `code_change`
- 来源 RUNTIME-02 R2
- 平台 `93da0937a0d4f079c01d1436ebe19085aef85a20`，esp32sim `e456a479400dc5b8441513c2310e389381655cc8`
- 环境 NanoC6 虚拟设备，受限虚拟 AP、固定间隔 BLE 中央及独立 Device Service

两种定时器装载和提前取消均按来宾写入读回。未观察到到期动作。
固定负载同时取得 UDP 回包、ATT 读取和通知。分时对照也少两个 UDP
请求，R2 仲裁保持 OPEN。固定负载代码与平台证据随配对改动保留。
[平台证据](https://github.com/m5agent/m5stack-esp-emulator/blob/93da0937a0d4f079c01d1436ebe19085aef85a20/docs/evidence/2026-12-12-c6-coex-r2/README.md) · [复现夹具](https://github.com/m5agent/m5stack-esp-emulator/tree/93da0937a0d4f079c01d1436ebe19085aef85a20/tests/firmware/c6_coex/r2) · [运行时提交](https://github.com/m5agent/esp32sim/commit/e456a479400dc5b8441513c2310e389381655cc8)

- [报告](report.md)
- [结构化结果](run.json)
- [脱敏测量摘要](evidence/measurement-summary.json)

真机 RF、源 8 的中断动作和应用的浏览器路径为 NOT RUN。
