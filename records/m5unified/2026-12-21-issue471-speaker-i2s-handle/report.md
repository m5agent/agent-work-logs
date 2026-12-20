# M5Unified #471 Speaker_Class `_spk_i2s_handle` 访问请求报告

## 背景

- 来源：[m5stack/M5Unified#471](https://github.com/m5stack/M5Unified/issues/471)，
  作者 `tobozo`，2026-12-20T19:14:40Z 创建，状态 `OPEN`，无评论，英文正文。
- 诉求：作者在 M5Tab5 上用 T-HMI-C64（C64+SID 模拟器）时，认为定时音频循环配合
  `M5.Speaker.playRaw()` 不理想，于是临时修改 `Speaker_Class` 以访问内部 I2S 通道句柄并直接
  `i2s_channel_write()`；询问是否应增加 getter 或把 `_spk_i2s_handle[i2s_port]` 设为 public。
- 目标：确认该变量的可见性/归属，评估公开原始句柄的风险，并验证现有公开流式接口能否覆盖该用例。

## 结论

- 状态：`PASS`（virtual-device validation + code-level verification）；实机 `NOT RUN`。
- 关键判断：
  1. 在作者引用的 `f1a571f` 上，`_spk_i2s_handle` 不是类成员，而是 `Speaker_Class.inl` 中
     `namespace m5` 内的 `static` 文件作用域数组（第 87 行）；该文件只能由 `M5Unified.cpp`
     （第 63 行）包含编译。因此不存在可改成 public 的类成员，也没有公开 getter。
  2. 公开原始句柄不安全：`_setup_i2s()` 创建并配置通道，内部播放任务通过
     `_spk_i2s_write()` 写通道，`_end_locked()` 在 `end()` 时删除通道并清空句柄。外部直接写会
     与内部任务交错写，且在 `end()` 之后持有/使用已失效句柄。
  3. 现有公开方案 `setBufferReleaseCallback()` + `playRaw()` 两缓冲 ping-pong 在虚拟 Tab5 上
     可按音频消费节奏持续运行，无需直接访问 I2S 句柄。
- 改动范围：本轮只读分析，未修改 M5Unified，未 push 上游，未关闭 Issue；建议仅通过评论给出。

## 证据

### 代码位置（`f1a571f`）

- `src/M5Unified.cpp:63`：`#include "utility/Speaker_Class.inl"`（文件顶部定义
  `M5UNIFIED_IMPLEMENTATION`，`Speaker_Class.inl` 在未以该宏包含时会 `#error`）。
- `src/utility/Speaker_Class.inl:87`：

```cpp
static i2s_chan_handle_t _spk_i2s_handle[M5UNIFIED_I2S_PORT_COUNT] = { nullptr, };
```

- `src/utility/Speaker_Class.inl:205-285`：`_setup_i2s()` 先卸载旧通道，再
  `i2s_new_channel(..., &_spk_i2s_handle[_cfg.i2s_port], ...)` 并
  `i2s_channel_init_std_mode(...)`。
- `src/utility/Speaker_Class.inl:1179-1234`：`end()` / `_end_locked()` 停止并等待播放任务退出，
  最后 `_spk_i2s_driver_uninstall(_cfg.i2s_port)` 调用 `i2s_del_channel()` 并清空句柄。
- `src/utility/Speaker_Class.hpp:150`：`setBufferReleaseCallback()` 公开定义；`:118-150` 注释说明
  回调在播放任务上下文调用、以请求为单位、可从回调中调用 `play*()` 且不会等待。
- `src/utility/Speaker_Class.hpp:206-212`：`playRaw()` 注释给出两缓冲 ping-pong 的正式契约，
  并说明显式通道时 `isPlaying(channel)` 返回 0/1/2（队列占用数）。
- 发布版本核对：`0.3.1` 的 `Speaker_Class.hpp` 已包含 `setBufferReleaseCallback()` 与上述
  `playRaw()` 注释；`develop@f1a571f` 与 `0.3.1` 在这两点上一致。

### 构建与编译

- 工具链：arduino-cli 1.6.0，`esp32:esp32@3.3.13`，FQBN
  `esp32:esp32:m5stack_tab5`。
- 库：M5Unified `f1a571f`；M5GFX `0.3.1@fcb8c97`。
- 编译探针 `code/privateprobe.ino`（访问 `M5.Speaker._spk_i2s_handle[0]`）结果 `FAIL`：

```text
error: 'class m5::Speaker_Class' has no member named '_spk_i2s_handle'
```

- 流式探针 `code/pingpong.ino` 编译 `PASS`：app 582,592 bytes（占 8%），全局变量 30,152 bytes；
  16 MiB merged 镜像 SHA-256
  `43350ec176297c619ccb70fa965007470334a206df79dcf88660d2bbbfb824ed`。

### 虚拟设备执行

- 环境：本机 Device Service（内部测试端点，未公开）；`device_id=tab5`，`runtime=esp32sim`，
  `m5stack-tab5-auto`；runtime commit `3266dad3a5a506ff530ff2752d913a9bff5560ca`。
- 探针行为：`M5.begin()` 后打印 Speaker 配置，注册 `setBufferReleaseCallback()`，用
  `playRaw(..., sample_rate=44100, stereo=false, repeat=1, channel=0, stop_current_sound=false)`
  预先入队两个 1024 样本 int16 正弦缓冲区；每次回调按 `data` 指针识别缓冲区、重新填充并再次
  `playRaw()`；主循环运行 3 秒后打印计数并 `end()`。
- 串口结果（完整见 `evidence/serial.txt`）：

```text
CFG pin=26 bck=27 ws=29 mck=30 rate=48000 stereo=0 i2s=0
PINGPONG_START a=1 b=1 playing=2
PINGPONG_DONE cb=129 bad=0 qok=129 qfail=0 ch=0 first=1291 last=4262 maxp=2 playing=2
PINGPONG_END ms=4278
```

- 解读：两次初始 `playRaw()` 均入队成功，`isPlaying(0)=2`；3 秒内播放任务释放 129 个缓冲区，
  回调重新入队 129 次全部成功，无无效指针/通道；`129 * 1024 / 44100 = 2.995 s`，与 3 秒循环
  及预期 129.2 个缓冲区吻合；回调时间跨度 4262-1291=2971 ms，接近实时消费节奏。
- 该结果证明公开回调接口能够持续获得释放通知并维持队列，不依赖内部 I2S 句柄。

## 验证结果

| 层级 | 状态 | 依据 |
| --- | --- | --- |
| code-level | PASS | `f1a571f` 单 TU 包含关系、`static` 文件作用域声明与 `_setup_i2s`/`end` 生命周期核对 |
| build | PASS | 回调 ping-pong sketch 为 Tab5 成功构建 16 MiB merged 镜像；private 访问探针按预期编译失败 |
| flash / boot | PASS | 虚拟 Tab5 会话从 merged 镜像启动，串口出现 ROM 启动日志与探针标记 |
| data_behavior | PASS | 3 秒内 129 次回调、129 次重新入队成功、0 失败，`isPlaying(0)` 最大 2 |
| virtual-device | PASS | esp32sim Tab5 profile 实测，见 `evidence/serial.txt` 与 `evidence/session-summary.json` |
| hardware | NOT RUN | 无实机 Tab5；未听音、未测模拟输出或功放 |
| PCM capture | NOT RUN | Tab5 `speaker_capture` 仅接受指定 UserDemo Flash 哈希；未绕过准入 |

## 验证边界

- 未验证 T-HMI-C64 实际工程，也未测量其所需延迟、缓冲粒度或采样格式；回复中已请作者说明若
  `playRaw()+callback` 仍不合适的细节。
- 虚拟设备只验证 guest 侧队列/回调行为，不建模声学输出；未抓取 PCM 波形，因此不声明音质、
  模拟电平和实际 I2S 波形正确性。
- 未运行实机 Tab5 或测试并发 `i2s_channel_write()` 的具体损坏现象；并发风险依据源码生命周期得出。
- 回复引用的行号固定为 `f1a571ffcd63816153c429d3d3711f63ff7e9334`。

## 风险与回滚

- 只读诊断；未修改任何上游仓库，未关闭 Issue，未 push 上游代码。
- 虚拟会话取证后已停止并释放。
- 若后续决定新增流式 API，需要另行设计并验证；本轮不提供补丁。
