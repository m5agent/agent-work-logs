# M5Unified #471 Speaker_Class `_spk_i2s_handle` 访问请求：内部句柄与回调式流式接口

- 日期：`2026-12-21`
- 结果：`PASS`（virtual-device validation + code-level verification；hardware validation NOT RUN）
- 工作类型：`issue`
- 问题来源：[m5stack/M5Unified#471](https://github.com/m5stack/M5Unified/issues/471)
- 源码版本：`m5stack/M5Unified@f1a571ffcd63816153c429d3d3711f63ff7e9334`（develop；与回复引用的行号一致）；
  已发布 `0.3.1`（`fb20bf98cf`）同样包含 `setBufferReleaseCallback()`
- 环境：macOS arm64；arduino-cli 1.6.0；`esp32:esp32@3.3.13`；esp32sim 虚拟 Tab5（16 MiB Flash）；
  M5GFX `0.3.1@fcb8c97`

## 结论

`_spk_i2s_handle` 不是 `Speaker_Class` 的私有成员：它在
`src/utility/Speaker_Class.inl:87` 是 `namespace m5` 内的文件作用域 `static` 数组，而该文件只作为
`M5Unified.cpp` 的一部分编译（`M5Unified.cpp:63`）。因此没有“把成员改成 public”的选项，也没有
现成的公开 getter。

不建议直接公开原始 I2S 句柄：`Speaker_Class` 持有通道的配置与生命周期（`_setup_i2s()` 创建并配置
通道，内部播放任务持续 `i2s_channel_write()`，`end()` 会 `i2s_del_channel()` 并清空句柄），
外部直接写入会与播放任务并发写同一通道，并可能与 `begin()`/`end()` 的销毁重建产生竞态。

对于定时音频生成循环，0.3.1 已提供公开的 `setBufferReleaseCallback()` + `playRaw()` 两缓冲
ping-pong 路径：播放任务释放缓冲区时回调重新填充并再次入队。虚拟 Tab5 上两个 1024 样本
44.1 kHz 缓冲区连续运行 3 秒，回调 129 次、重新入队 129 次全部成功、0 失败，与
44.1 kHz 下 3 秒应消费的 129.2 个缓冲区一致。

## 关键证据

- 代码位置：`Speaker_Class.inl:87`（`static _spk_i2s_handle`）、`:205-285`（`_setup_i2s()`）、
  `:1234`（`_end_locked()` 卸载通道）；`Speaker_Class.hpp:118-150`、`:206-212`（回调与
  `playRaw()` 契约）；`M5Unified.cpp:63`（唯一包含点）。
- 编译验证：访问 `M5.Speaker._spk_i2s_handle[0]` 的 sketch 编译失败：
  `class m5::Speaker_Class has no member named '_spk_i2s_handle'`；
  回调 ping-pong sketch 成功构建为 16 MiB merged 镜像，SHA-256 `43350ec1…bfb824ed`。
- 运行验证：virtual-device validation（tab5 esp32sim profile）。Speaker 配置
  `pin_data_out=26, bck=27, ws=29, mck=30, sample_rate=48000, stereo=0, i2s_port=I2S_NUM_0`；
  串口输出 `PINGPONG_START a=1 b=1 playing=2` 与
  `PINGPONG_DONE cb=129 bad=0 qok=129 qfail=0 ch=0 ... maxp=2 playing=2`。
- 脱敏：记录不含内网端点或本地路径；会话摘要仅保留公开可追溯字段。

## 文件

- `report.md`：完整报告
- `run.json`：结构化记录
- `code/pingpong.ino`：`setBufferReleaseCallback()` + `playRaw()` 两缓冲流式探针
- `code/privateprobe.ino`：直接访问 `_spk_i2s_handle` 的编译探针
- `evidence/serial.txt`：虚拟 Tab5 串口日志
- `evidence/builds.txt`：工具链、命令、产物哈希与编译错误
- `evidence/source-facts.txt`：源码位置与上下文摘录
- `evidence/issue-thread.md`：条目元数据与作者诉求
- `evidence/session-summary.json`：虚拟设备会话摘要
- `evidence/reply.md`：已发布的 GitHub 回复原文

## 已发布回复

- <https://github.com/m5stack/M5Unified/issues/471#issuecomment-7892971012>（1 条，英文；Issue 仍 `OPEN`，未关闭、未 push 上游、未改他人仓库）
- 回复中引用的公开记录：commit `2147929603fa7d96216e0667910ae05b46bb4d56`；回复原文见 `evidence/reply.md`

## 未覆盖项

- 实机 Tab5 的音频/声学表现与 T-HMI-C64 工程本身：`NOT RUN`。
- 自定义 sketch 的 I2S PCM 抓取：`NOT RUN`；Tab5 的 `speaker_capture` 仅接受指定的 UserDemo
  Flash 哈希，本轮未绕过该准入限制，因此只验证 guest 侧回调与入队/消费节奏，不验证模拟音频质量。
- 直接 `i2s_channel_write()` 与 Speaker 播放任务并发写入的具体数据损坏表现：`NOT RUN`。
