# 最近审查全人工的根因：qemu 文件缺失导致 esp32sim 也被拒绝

- 日期：`2026-12-04`
- 结果：`PASS`（新任务恢复自动通过；老 coverage 记录无 BIN，不能原地重跑）
- 工作类型：`code_change`
- 问题来源：用户反馈“最近的审查结果怎么全部都是需要人工的”
- 源码版本：`firmware-review-service @ ee2d788`
- 环境：macOS arm64；审查服务；Device Service esp32sim；saved-snapshot；无真机

## 结论

最近大批 `E_SIM_COVERAGE` 不是审查规则问题，而是**设备目录把所有设备的
`creatable` 标成了 false**：

```text
cardputer: creatable=false
missing: .../qemu-system-xtensa, .../pc-bios, .work/bin/esp-emu
runtimes.esp32sim.backend_ready=true
```

qemu 文件缺失，但 esp32sim 后端是 ready 的。审查服务的 `execution_plan` 只看
top-level `creatable`，在选 runtime 之前就拒绝了所有设备，导致新任务全部
`E_SIM_COVERAGE`，一条都跑不到 guest。

修复：`creatable=false` 时，如果 `preferred_device_runtime(device) == esp32sim`，
仍然允许执行；后续 session 会走 esp32sim。


## 补充：qemu 回退已移除

用户明确 qemu 已退役后，普通 whole-device/review-sta 路径已不再回退 qemu：

- `preferred_device_runtime()` 没有 esp32sim 时返回 None，直接报覆盖不足；
- review-sta esp32sim admission 失败时只创建 **esp32sim offline** 会话，不再尝试 qemu-wifi；
- 普通 esp32sim session 创建失败时不再改 runtime=qemu 重试。

复测 `job-3ad8afc71c61`（GPS & GNSS Monitor 重跑）：`done/SIM_VERIFIED`，
runtime `esp32sim`，profile `review-sta`，60 秒观察和输入变化正常。

## 验证

用一条有 BIN 的旧任务在修复后重跑：

- `job-e510481435d0` / GPS & GNSS Monitor / STICKS3
- 结果：**done / SIM_VERIFIED**
- runtime：`esp32sim`，profile `review-sta`
- 60 秒观察、界面出现、输入有变化；结论仅备注“网络或云端功能、部分功能声明未验证”，没有转人工。

说明修复后新任务可以正常自动判定。

## 为什么老记录还是人工

- 29 条 `E_SIM_COVERAGE` 是在 admission 阶段就失败，**没有下载/保存 firmware.bin**，
  不能 saved-snapshot 原地重跑；需要新批次重新提交。
- 13 条 `E_CONTENT_MANUAL` 是 Cathack / ARQAN 等攻击/无线测试工具，内容人工是
  **刻意保留**，不应该自动放行。
- 5 条 `E_INTERNAL` 是旧版本审查服务执行异常，需要新批次重跑。
- 因此用户看到的“最近全部人工”主要是旧记录 + admission bug 的叠加，不是新规则
  要把所有固件都判人工。

## 关联

- 代码提交：`ee2d788`（允许 qemu 文件缺失时使用 esp32sim）
- 测试：`python3 -m unittest discover -s tests -v`，**594 项通过**
- 之前后端切换记录：
  `records/firmware-review-service/2026-12-01-esp32sim-backend-switch/`

## 未覆盖项

- 旧 29 条 `E_SIM_COVERAGE` 无 BIN，未重跑；
- 13 条攻击工具内容人工仍保留；
- 5 条 `E_INTERNAL` 待新批次观察；
- 物理设备复跑：`NOT RUN`。
