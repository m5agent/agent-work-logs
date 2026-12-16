# m5stack/esphome-yaml #143 GC0308 AGC 增益修复与语音配置升级复核

- 日期：`2026-12-16`
- 结果：`PARTIAL`（virtual-device validation：atoms3r-cam 启动、GC0308 增益寄存器回读 0x00→0x14、四款语音配置构建与虚拟启动 `PASS`；黑屏成像与语音/音频实机行为 `NOT RUN`）
- 工作类型：`pr_review`
- 问题来源：<https://github.com/m5stack/esphome-yaml/pull/143>
- 源码版本：`m5stack/esphome-yaml` @ `22e74eb9d3df5ecc193762bba4552cfa5510ca97`（base），`parker-int64/esphome-yaml` @ `d09a229ba0e0cbeb7ec0a1c5ecb941d8309c66ed`（PR head）
- 环境：macOS arm64 主机；ESPHome `2026.11.3` 本地 venv（ESP-IDF `5.5.6`）；本机 Device Service esp32sim profiles `atoms3r-cam`、`atoms3r`、`stackchan`；未接硬件

## 结论

PR 在 `common/cameras/gc0308-controls.yaml` 的 `cam_apply` 中恢复 GC0308
`GLOBAL_GAIN`（page 0，寄存器 `0x50`）为厂商默认 `0x14`，并把四个语音助手配置的
`project.version` 升到 `2026.11.3`、audio-stack 外部组件切到 `v2026.12.0`，同时移除
YAML 中的 `espressif/esp-dl==3.3.15` 覆盖。五个受影响的 factory 配置在 ESPHome
2026.11.3 下均可配置并完整编译，未发现阻塞性缺陷。

虚拟设备验证确认：PR 固件在 `atoms3r-cam` 上正常启动到 `setup() finished successfully!`，
85 秒会话输出 `Received 7 images in last 60s`，无增益写入告警；本地诊断回读显示 main
基线在 `esp32_camera` setup 后 `0x50=0x00`，PR 固件在 `cam_apply` 后为 `0x50=0x14`
（page 0）。四款语音配置分别在 `atoms3r`/`stackchan` 虚拟设备上启动完成且
audio stack 就绪。真实 GC0308 成像亮度/黑屏现象因 esp32sim 仅建模 SCCB 寄存器、不建模
传感器图像处理，未能在虚拟设备复现，需实机确认；音频/语音实机行为同样 `NOT RUN`。

非阻塞观察：

1. `s->set_reg` 原始寄存器写入不更新驱动 `status.agc_gain`（保持 0）；当前 ESPHome
   生成代码只在 setup 调用一次 `update_camera_parameters()`，配置也没有暴露 AGC 控件，
   暂无功能影响。
2. `min_version` 保留 `2026.11.0`；audio-stack `v2026.12.0` 文档要求 ESPHome 2026.11.0+，
   且该组件自身声明 `esp-sr 2.6.0`/`esp-dl 3.3.15`，因此移除 YAML pin 与 `min_version`
   一致；本次只实际构建/运行了 2026.11.3。
3. `atoms3r-voice-base-satellite` 与 `atoms3r-voice-pyramid-satellite` 的 app 分区余量
   分别为 10%/11%（Flash 90.0%/88.9%），可编译但余量偏紧。
4. `stackchan-voice-assistant` 配置校验出现既有 `transparency_key` 脱敏启发式告警，
   字段来自未改动的 `m5stack/esphome` 外部组件 schema，与本 PR 无关。

## 关键证据

- 构建与配置：`evidence/build-summary.txt`、`evidence/config-summary.txt`
- 代码链路：`evidence/code-evidence.txt`
- 虚拟设备摘要：`evidence/virtual-device-summary.txt`
- 串口（已脱敏）：`evidence/serial-atoms3r-cam-redacted.txt`、
  `evidence/serial-atoms3r-cam-long-redacted.txt`、
  `evidence/serial-cam-diag-pr-redacted.txt`、`evidence/serial-cam-diag-base-redacted.txt`、
  `evidence/serial-atom-voices3r-redacted.txt`、
  `evidence/serial-atoms3r-voice-base-redacted.txt`、
  `evidence/serial-atoms3r-voice-pyramid-redacted.txt`、
  `evidence/serial-stackchan-voice-redacted.txt`
- 诊断插桩说明：`evidence/diagnostic-instrumentation.txt`

## 文件

- `report.md`：完整报告
- `run.json`：结构化记录
- `evidence/`：构建摘要、代码引用、脱敏串口与虚拟设备汇总
- `patches/`：不适用（只读复核，未修改 PR）
- `code/`：不适用（复现仅在本地工作区执行，未提交上游）

## 未覆盖项

- **hardware `NOT RUN`**：无 AtomS3R-CAM、AtomS3R、AtomS3R Voice Base/Pyramid、StackChan 实机；
  GC0308 在 `GLOBAL_GAIN=0x14` 下的真实画面亮度/黑屏是否消除、AGC/曝光行为、
  camera 10 fps 持续推流均未实测。
- **HA / API 与音频链路 `NOT RUN`**：未连接 Home Assistant，未验证相机 10 fps 推流与
  分辨率切换；语音配置仅验证编译与虚拟启动，未验证麦克风采集、唤醒词、AEC/AFE、
  喇叭输出与音频质量。
- **实机外设模型缺口**：虚拟设备缺少 si5351/aw87559 等模型，Pyramid 串口出现对应错误；
  `atoms3r-voice-base` 出现 pi4ioe5v6408 写告警；`stackchan` 出现 axp2101 保留码告警；
  这些均未阻止 `setup() finished successfully!`，归因为模拟器外设模型范围而非本 PR。
- **旧版 ESPHome 回归 `NOT RUN`**：未在 ESPHome 2026.11.0/11.1/11.2 上重新构建语音配置；
  仅按 audio-stack 文档与组件内 pin 判断 `min_version: 2026.11.0` 兼容。
