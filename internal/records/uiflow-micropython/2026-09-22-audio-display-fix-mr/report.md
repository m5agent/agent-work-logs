# UIFlow2 修复与实机验证完整报告

## 1. 任务背景

用户要求：把前一天实机测试发现的问题（原公开 issue #110–#114，改为内网 issue #6–#10）修复，
编译新固件并**由 agent 自己烧录复现**，确认问题解决后向内网 GitLab 仓库提交 MR（可引用 issue）。

## 2. 前置：issue 迁移与根因定位

- 内网 issue #6–#10 已按同样证据提交（项目 id 163）。
- `#10` 的根因不是"配置问题"而是代码缺陷：用固件 ELF 对崩溃栈做 addr2line 反查，
  落在 `esp_codec_dev` 的 `set_drv_fs()`（`audio_codec_data_i2s.c:267`）——该组件在
  `i2s_channel_reconfig_std_slot()` 失败时执行 `*(int *) 0 = 0`（主动制造 StoreProhibited）。
  失败原因是板级初始化先 `i2s_channel_enable()` 再交给 `esp_codec_dev_open()`。
  详见 `evidence/crash-root-cause.txt`。
- 复现方式：`repl_exec` 里用 `_thread` 把 `audio.Player(None)` 延迟 3 s 执行，使串口监视器已恢复，
  从而拿到完整 panic 输出（直接同步调用会因监视器暂停而丢掉 backtrace）。

## 3. 修复清单（分支 `m5agent/uiflow2-fixes-20260922`）

| 提交 | 内容 |
| --- | --- |
| `38312aea` | 绑定层 + 文档：#6 音量语义、#7 字体类型校验（新增 `m5_font_type`，覆盖 Lcd 6 处与 Widgets 2 处）、#8 `lv_utils` 冻结解耦、#9 文档修复与 md 重新生成 |
| `9f4966cb` | ADF：#10 板级 I2S 初始化不再预 enable、校验初始化结果、把 I2S 端口交还 ADF 流、`vfs_stream` 接受普通路径 |
| `5c106650` | 回退 StopWatch RTC 示例改动（实机证明原示例正确） |

关键实现点：

- `m5_font_type` 是一个只为字体对象存在的类型；所有 `FONTS.*` 对象改用它，绑定层用
  `mp_obj_is_type()` 校验后抛 `TypeError`，避免把任意对象当 `font_obj_t*` 解引用。
- `lv_utils` 从 `libs/manifest_basic.py` 移到 8 个 LVGL 板卡 manifest（Tab5X 继承 Tab5），
  冻结集合与 `MICROPY_PY_LVGL` 对齐。
- 板级音频：`ut_i2s_init()` 检查 `i2s_new_channel`/`i2s_channel_init_*`，失败即释放并返回错误；
  `board_codec_init()` 校验 I2C/I2S 与句柄、校验 `esp_codec_dev_open()`；成功后 `ut_i2s_deinit()`
  把端口交给 ADF 自己的 `i2s_stream`（`BOARD_I2S_STREAM_CFG_DEFAULT()`）。
- ADF glue：`board_codec_init()` 返回 NULL 时抛 `OSError`，不再进入 NULL 句柄分支。

## 4. 构建

环境：Apple Silicon + 本地镜像 `uiflow-idf:v5.5.4`（官方 `espressif/idf:v5.5.4` + `quilt` + `future`）。

```bash
docker run --rm -v "$PWD":/work -w /work/m5stack uiflow-idf:v5.5.4 bash -lc \
  'source /opt/esp/idf/export.sh; make BOARD=<BOARD> PYTHON=/opt/esp/python_env/idf5.5_py3.12_env/bin/python pack_all'
```

| 板 | 镜像 | 大小 (B) | SHA-256 |
| --- | --- | --- | --- |
| StickS3 | `uiflow-38312aea-esp32s3-spiram-8mb-sticks3-v2.5.3-20260922.bin` | 8,384,512 | `770f0b1c8efe9bcff89b89e87c55f5d25ce40537cc031dbc187f66a9f07b17dc` |
| StopWatch | `uiflow-9f4966cb-esp32s3-spiram-16mb-stopwatch-v2.5.3-20260922.bin` | 16,773,120 | `e0dd917acb9c32724e3fce7fbed730d3bdf0239eaf5bb6bb23576bcc1b36f523` |

两台设备的固件额外带**本地台架改动** `MICROPY_HW_ENABLE_UART_REPL=1`（台架串口只接 UART0），
该改动不属于 MR 内容。固件由测试中台的 `flash_and_smoke_test` 任务烧录（含 "WiFi initialized" 串口断言）。

## 5. 实机验证结果

| 项 | StickS3 | StopWatch |
| --- | --- | --- |
| #6 `setVolumePercentage(50)` / `(0.25)` / `(100)` | 127(49.8%) / 63(24.7%) / 255(100.0%) | 127(49.8%) / 63(24.7%) |
| #7 `drawString(...,1)` | `TypeError`（旧固件重启） | `TypeError` |
| #7 `Widgets.Label.setFont(7)` | `TypeError` | `TypeError` |
| #7 正确字体对象 | 正常绘制 | 正常绘制 |
| #8 `import lv_utils` | `no module named 'lv_utils'`（旧：`no module named 'lvgl'`） | `LV_UTILS_OK`（LVGL 板保留，回归通过） |
| #10 ADF 录制 2 s | `RECORD_DONE 3206` | `RECORD_DONE 3206` |
| #10 ADF 回放（sync） | `PLAY_DONE` | `PLAY_DONE` |
| #10 未回收 M5 音频栈 | `OSError('audio: codec/I2S init failed …')`，不重启 | 同左 |

`#9`：对重新生成的文档全量 `compile()` 审计 → **2543 块 / 0 语法错误**（修复前 2303 块 / 9 错误）。

自我纠正：`rtc.init()` 的实机布局为 `(year, month, day, hour, minute, second, 忽略, usec)`
（`m5stack/machine_rtc.c:290` 传 `hour_index=3`），而 `datetime()/local_datetime()` 返回/接受
`(year, month, day, weekday, hour, minute, second, usec)`。原示例正确，issue #9 中的怀疑已更正。

## 6. 交付

- MR `!563`（内网 GitLab，Closes #6 #7 #8 #9 #10），分支 `m5agent/uiflow2-fixes-20260922`，
  tip `5c1066501`。
- 备份证据：本记录 `evidence/` 下 4 份（崩溃根因、两台设备的验证输出、issue/MR 清单）。

## 7. 未覆盖与风险

- 未在 CoreS3 / AtomS3 / Tab5 等其他板卡上复测绑定层与 manifest 改动。
- ADF 音频只验证 AMR 录制+回放的组合；MP3/WAV 写入路径与网络流未覆盖。
- 固件只在带 UART-REPL 的本地构建上验证，未验证出厂 USB-CDC 控制台路径下的同样流程
  （底层改动与 REPL 无关，但严格来说该路径未复测）。
- MR 依赖维护者评审；issue #6–#10 仍处于 open 状态，合并后由 `Closes` 关闭。
