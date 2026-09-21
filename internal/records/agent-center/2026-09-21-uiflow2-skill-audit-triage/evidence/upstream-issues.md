# 提交到 m5stack/uiflow-micropython 的 issue（2026-09-21）

全部由 `m5agent` 提交，状态 `OPEN`，未评论、未关闭、未改动仓库代码或文档。
每条 issue 的正文都自带源码位置与实测数据，不依赖内部链接。

| # | 标题 | 依据（仓库内位置 + 实测） |
| --- | --- | --- |
| [110](https://github.com/m5stack/uiflow-micropython/issues/110) | Speaker.setVolumePercentage() documented as 0-100% but implemented as a 0.0-1.0 ratio (values >1 silently set max volume) | `docs/source/hardware/speaker.rst:233-244` 写 0–100%；`m5stack/components/M5Unified/mpy_m5spk.cpp:285-301` 按 0.0–1.0 处理且 >1.0 直接钳到 1.0；真机 `setVolumePercentage(5/25/50/100)` 一律得到 `getVolume()==255`，`getVolumePercentage()` 除 255 外恒为 0.0；仓库内示例（`examples/unit/miniscales/...:159` 用 0.6、`examples/unit/pdm/pdm_cores3_example.py:32` 用 1）实际是比值写法 |
| [111](https://github.com/m5stack/uiflow-micropython/issues/111) | M5.Lcd.drawString()/textWidth() reboot the board when the font argument is not a font object | `m5stack/components/M5Unified/mpy_m5gfx.cpp` 1187/1210/1233 及 221/291/298/323 都是 `((font_obj_t *)args[ARG_font].u_obj)->font` 无类型检查；真机传 `1` 复现 2 次：REPL 超时、`ticks_ms()` 归零、设备自行重启；传 `M5.Lcd.FONTS.DejaVu18` 正常 |
| [112](https://github.com/m5stack/uiflow-micropython/issues/112) | lv_utils is frozen on boards built without LVGL, so import lv_utils always fails (e.g. StickS3) | `m5stack/libs/manifest_basic.py:12` 无条件 include；`m5stack/libs/lv_utils/__init__.py:5` `import lvgl as lv`；StickS3 `mpconfigboard.cmake:10` `MICROPY_PY_LVGL 0`；真机 `import lv_utils` → `ImportError: no module named 'lvgl'`，镜像里却有 `lv_utils/*.py` |
| [113](https://github.com/m5stack/uiflow-micropython/issues/113) | UIFlow2 docs: 9 of 2303 Python examples fail to compile, plus wrong class names, paths and signatures | 2303 个 Python 代码块全量 `compile()` 得 9 处语法错误（清单见 `doc-codeblock-audit.txt`，源在 `docs/source/*.rst` 与 `m5stack/libs/**` docstring）；另有 `M5Led`/`M5LED`、`defalut.jpg`、`M5Scale(mode=)` vs `show_mode`、`Mic.recordWavFile` 无文档、`hardware.RTC` 无参考文档且 StopWatch 示例参数顺序错误、IMU 单位标注、I2C 引脚、StickS3 LVGL 描述等，均逐条给出文件行号 |
| [114](https://github.com/m5stack/uiflow-micropython/issues/114) | audio.Recorder / audio.Player (ESP-ADF) hang and reboot StickS3, but the StickS3 audio example uses them | `examples/controllers/sticks3/sticks3_audio_example.py:7-9,83-84` 与 `docs/source/controllers/sticks3.rst:132-138` 就是 ADF 录放流程；真机 3 次独立复现挂死+重启且录音文件从未生成；同板 `M5.Speaker`/`M5.Mic`（含 `Mic.recordWavFile` 生成 32044 B 合法 WAV）正常 |

创建时间（UTC）：#110 10:46:59、#111 10:47:05、#112 10:47:08、#113 10:47:13、#114 10:47:18。

## 未提交 issue 的相关发现（保留在本记录）

- agent 中心侧：硬件任务未绑定 `device_node_id` 导致 task_tools 设备工具全线 409；工作记录发布环节
  识别不到任务工作区里已写好的记录；这两条属于内部控制面实现，不对外提 issue。
- 已有公开 issue #109（DualKey ChainBus）与本次发现无关，未回复、未关闭。
